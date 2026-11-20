#include "video_capture.h"
#include <QtCore/QDeadlineTimer>
#include <QtGui/QPainter>
#include <windows.h>
#include <shobjidl_core.h>
#include <dwmapi.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#include <roapi.h>
#include <windows.graphics.capture.interop.h>
#include <windows.graphics.directx.direct3d11.interop.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Graphics.Capture.h>
#include <winrt/Windows.Graphics.DirectX.Direct3D11.h>
#include <atomic>
#include <cstring>
#include <vector>

namespace wpsrecorder {
namespace {
using namespace winrt;
using namespace winrt::Windows::Graphics::Capture;
using namespace winrt::Windows::Graphics::DirectX;
using namespace winrt::Windows::Graphics::DirectX::Direct3D11;

QString captureError(const char* operation, const hresult_error& error) {
    return QString("%1 (0x%2): %3").arg(QString::fromLatin1(operation))
        .arg(static_cast<quint32>(error.code().value), 8, 16, QChar('0'))
        .arg(QString::fromWCharArray(error.message().c_str()));
}
}

namespace {
LRESULT CALLBACK pickerHostProcedure(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    if (message == WM_COMMAND && LOWORD(wparam) == IDOK) {
        SetWindowLongPtrW(window, GWLP_USERDATA, 1);
        return 0;
    }
    return DefWindowProcW(window, message, wparam, lparam);
}

struct WindowIdentity {
    QString title;
    QSize size;
};

WindowIdentity windowIdentity(HWND window) {
    wchar_t title[1024]{};
    RECT bounds{};
    if (!GetWindowTextW(window, title, 1024) ||
        FAILED(DwmGetWindowAttribute(window, DWMWA_EXTENDED_FRAME_BOUNDS, &bounds, sizeof(bounds))))
        return {};
    return {QString::fromWCharArray(title), QSize(bounds.right - bounds.left, bounds.bottom - bounds.top)};
}

int matchingWindows(const WindowIdentity& identity) {
    struct Match { const WindowIdentity& identity; int count = 0; } match{identity};
    EnumWindows([](HWND window, LPARAM data) -> BOOL {
        auto& match = *reinterpret_cast<Match*>(data);
        if (IsWindowVisible(window) && !IsIconic(window)) {
            const auto candidate = windowIdentity(window);
            if (candidate.title == match.identity.title && candidate.size == match.identity.size)
                ++match.count;
        }
        return TRUE;
    }, reinterpret_cast<LPARAM>(&match));
    return match.count;
}

int matchingDisplays(const QSize& size) {
    struct Match { const QSize& size; int count = 0; } match{size};
    EnumDisplayMonitors(nullptr, nullptr, [](HMONITOR, HDC, LPRECT bounds, LPARAM data) -> BOOL {
        auto& match = *reinterpret_cast<Match*>(data);
        if (QSize(bounds->right - bounds->left, bounds->bottom - bounds->top) == match.size)
            ++match.count;
        return TRUE;
    }, reinterpret_cast<LPARAM>(&match));
    return match.count;
}

struct PickerHost {
    HWND window = nullptr;
    ~PickerHost() { close(); }
    void close() {
        if (IsWindow(window)) DestroyWindow(window);
        window = nullptr;
    }
};

void pumpPickerMessages() {
    MSG message{};
    while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    MsgWaitForMultipleObjects(0, nullptr, FALSE, 30, QS_ALLINPUT);
}

void drawDesktopPointer(QImage& image, QPoint position, const DXGI_OUTDUPL_POINTER_SHAPE_INFO& shape,
                        const std::vector<BYTE>& bytes) {
    const bool mono = shape.Type == DXGI_OUTDUPL_POINTER_SHAPE_TYPE_MONOCHROME;
    const auto minPitch = mono ? (size_t(shape.Width) + 7) / 8 : size_t(shape.Width) * 4;
    if (!shape.Width || !shape.Height || shape.Width > INT_MAX || shape.Height > INT_MAX ||
        !shape.Pitch || shape.Pitch > INT_MAX || shape.Pitch < minPitch ||
        shape.Height > bytes.size() / shape.Pitch || (mono && shape.Height % 2)) return;
    const int width = int(shape.Width);
    const int height = int(shape.Height) / (mono ? 2 : 1);
    if (shape.Type == DXGI_OUTDUPL_POINTER_SHAPE_TYPE_COLOR) {
        const QImage pointer(bytes.data(), width, height, int(shape.Pitch), QImage::Format_ARGB32);
        QPainter painter(&image);
        painter.drawImage(position, pointer);
        return;
    }
    if (!mono && shape.Type != DXGI_OUTDUPL_POINTER_SHAPE_TYPE_MASKED_COLOR) return;
    const auto clipped = QRect(position, QSize(width, height)).intersected(image.rect());
    for (int y = clipped.top(); y <= clipped.bottom(); ++y) {
        auto* row = reinterpret_cast<QRgb*>(image.scanLine(y));
        const auto* shapeRow = bytes.data() + size_t(y - position.y()) * shape.Pitch;
        for (int x = clipped.left(); x <= clipped.right(); ++x) {
            const int column = x - position.x();
            if (mono) {
                const unsigned mask = 0x80u >> (column % 8);
                const bool andBit = shapeRow[column / 8] & mask;
                const bool xorBit = shapeRow[size_t(height) * shape.Pitch + column / 8] & mask;
                row[x] = ((andBit ? row[x] : 0) ^ (xorBit ? 0xffffff : 0)) | 0xff000000;
            } else {
                QRgb pixel;
                std::memcpy(&pixel, shapeRow + size_t(column) * sizeof(pixel), sizeof(pixel));
                row[x] = (qAlpha(pixel) ? row[x] ^ pixel : pixel) | 0xff000000;
            }
        }
    }
}
}

QString validatePrimaryPickerSelection(QSize selected, QSize primary, int matches, bool isWindow) {
    if (selected == primary && matches == 1 && !isWindow) return {};
    return "For Primary display or Region, choose Share your screen and select the primary display. "
           "To record an app, set Capture range to Window and click Start again.";
}

struct VideoCapture::Impl {
    explicit Impl(bool interactive)
        : apartment(RoInitialize(interactive ? RO_INIT_SINGLETHREADED : RO_INIT_MULTITHREADED)) {}
    const HRESULT apartment;
    com_ptr<ID3D11Device> device;
    com_ptr<ID3D11DeviceContext> context;
    com_ptr<ID3D11Texture2D> staging;
    com_ptr<IDXGIOutputDuplication> duplication;
    QSize desktopSize;
    int desktopRotation = 0;
    DXGI_OUTDUPL_POINTER_POSITION pointerPosition{};
    DXGI_OUTDUPL_POINTER_SHAPE_INFO pointerShape{};
    std::vector<BYTE> pointerBytes;
    IDirect3DDevice frameDevice{nullptr};
    HWND targetWindow = nullptr;
    GraphicsCaptureItem item{nullptr};
    Direct3D11CaptureFramePool pool{nullptr};
    GraphicsCaptureSession session{nullptr};
    winrt::Windows::Graphics::SizeInt32 size{};
    std::shared_ptr<std::atomic_bool> closed = std::make_shared<std::atomic_bool>(false);

    ~Impl() {
        try { if (session) session.Close(); } catch (const hresult_error&) {}
        try { if (pool) pool.Close(); } catch (const hresult_error&) {}
        session = nullptr;
        pool = nullptr;
        item = nullptr;
        if (SUCCEEDED(apartment)) RoUninitialize();
    }

    QString open(HMONITOR monitor, HWND window, bool allowDuplication) {
        targetWindow = window;
        const char* operation = "Initialize Windows Graphics Capture";
        try {
            if (apartment != RPC_E_CHANGED_MODE) check_hresult(apartment);
            if (!GraphicsCaptureSession::IsSupported()) return "Windows Graphics Capture is unavailable";
            auto factory = get_activation_factory<GraphicsCaptureItem, IGraphicsCaptureItemInterop>();
            operation = window ? "Create capture item for window" : "Create capture item for monitor";
            if (window)
                check_hresult(factory->CreateForWindow(window, guid_of<IGraphicsCaptureItem>(), put_abi(item)));
            else {
                const HRESULT result = factory->CreateForMonitor(monitor, guid_of<IGraphicsCaptureItem>(), put_abi(item));
                if (result == E_ACCESSDENIED && allowDuplication) return openDesktopDuplication(monitor);
                check_hresult(result);
            }
            return startCapture(true);
        } catch (const hresult_error& error) {
            return captureError(operation, error);
        }
    }

    QString openDesktopDuplication(HMONITOR monitor) {
        try {
            com_ptr<IDXGIFactory1> factory;
            check_hresult(CreateDXGIFactory1(__uuidof(IDXGIFactory1), factory.put_void()));
            for (UINT adapterIndex = 0;; ++adapterIndex) {
                com_ptr<IDXGIAdapter1> adapter;
                const HRESULT nextAdapter = factory->EnumAdapters1(adapterIndex, adapter.put());
                if (nextAdapter == DXGI_ERROR_NOT_FOUND) break;
                check_hresult(nextAdapter);
                for (UINT outputIndex = 0;; ++outputIndex) {
                    com_ptr<IDXGIOutput> output;
                    const HRESULT nextOutput = adapter->EnumOutputs(outputIndex, output.put());
                    if (nextOutput == DXGI_ERROR_NOT_FOUND) break;
                    check_hresult(nextOutput);
                    DXGI_OUTPUT_DESC description{};
                    check_hresult(output->GetDesc(&description));
                    if (!description.AttachedToDesktop || description.Monitor != monitor) continue;
                    check_hresult(D3D11CreateDevice(adapter.get(), D3D_DRIVER_TYPE_UNKNOWN, nullptr,
                        D3D11_CREATE_DEVICE_BGRA_SUPPORT, nullptr, 0, D3D11_SDK_VERSION,
                        device.put(), nullptr, context.put()));
                    check_hresult(output.as<IDXGIOutput1>()->DuplicateOutput(device.get(), duplication.put()));
                    const auto bounds = description.DesktopCoordinates;
                    desktopSize = QSize(bounds.right - bounds.left, bounds.bottom - bounds.top);
                    if (description.Rotation >= DXGI_MODE_ROTATION_ROTATE90)
                        desktopRotation = 90 * (description.Rotation - DXGI_MODE_ROTATION_IDENTITY);
                    return {};
                }
            }
            return "WGC monitor access denied (0x80070005); DXGI could not find the primary display";
        } catch (const hresult_error& error) {
            return captureError("WGC monitor access denied (0x80070005); initialize DXGI Desktop Duplication", error);
        }
    }

    QImage readTexture(ID3D11Texture2D* texture, QSize frameSize) {
        if (!staging) {
            D3D11_TEXTURE2D_DESC description{};
            texture->GetDesc(&description);
            description.Usage = D3D11_USAGE_STAGING;
            description.BindFlags = 0;
            description.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
            description.MiscFlags = 0;
            check_hresult(device->CreateTexture2D(&description, nullptr, staging.put()));
        }
        QImage copy(frameSize, QImage::Format_RGB32);
        if (copy.isNull()) throw hresult_error(E_OUTOFMEMORY, L"Cannot allocate captured frame");
        context->CopyResource(staging.get(), texture);
        D3D11_MAPPED_SUBRESOURCE mapped{};
        check_hresult(context->Map(staging.get(), 0, D3D11_MAP_READ, 0, &mapped));
        for (int row = 0; row < frameSize.height(); ++row) {
            const auto* source = static_cast<const BYTE*>(mapped.pData) + size_t(row) * mapped.RowPitch;
            std::memcpy(copy.scanLine(row), source, size_t(copy.bytesPerLine()));
        }
        context->Unmap(staging.get(), 0);
        return copy;
    }

    QString pollDesktop(QImage& image) {
        try {
            DXGI_OUTDUPL_FRAME_INFO info{};
            com_ptr<IDXGIResource> resource;
            const HRESULT result = duplication->AcquireNextFrame(0, &info, resource.put());
            if (result == DXGI_ERROR_WAIT_TIMEOUT) return {};
            check_hresult(result);
            struct Frame {
                IDXGIOutputDuplication* source;
                ~Frame() { source->ReleaseFrame(); }
            } frame{duplication.get()};

            if (info.LastMouseUpdateTime.QuadPart) pointerPosition = info.PointerPosition;
            if (info.PointerShapeBufferSize) {
                pointerBytes.resize(info.PointerShapeBufferSize);
                UINT size = 0;
                check_hresult(duplication->GetFramePointerShape(info.PointerShapeBufferSize,
                    pointerBytes.data(), &size, &pointerShape));
                pointerBytes.resize(size);
            }
            // The initial pointer-only update can precede the first real desktop image.
            if (!staging && !info.LastPresentTime.QuadPart) return {};
            const auto texture = resource.as<ID3D11Texture2D>();
            D3D11_TEXTURE2D_DESC description{};
            texture->GetDesc(&description);
            const QSize nativeSize(int(description.Width), int(description.Height));
            const auto expected = desktopRotation % 180 ? desktopSize.transposed() : desktopSize;
            if (nativeSize != expected || description.Format != DXGI_FORMAT_B8G8R8A8_UNORM)
                return "DXGI primary display format or size changed during recording";
            auto copy = readTexture(texture.get(), nativeSize);
            if (desktopRotation) copy = copy.transformed(QTransform().rotate(desktopRotation));
            if (copy.isNull()) return "Cannot allocate rotated desktop frame";
            if (pointerPosition.Visible) {
                const auto point = pointerPosition.Position;
                drawDesktopPointer(copy, QPoint(point.x, point.y), pointerShape, pointerBytes);
            }
            image = std::move(copy);
            return {};
        } catch (const hresult_error& error) {
            return captureError("Read DXGI primary display frame", error);
        }
    }

    QString openWithPicker(HWND window, const std::function<QString()>& afterConsent) {
        targetWindow = window;
        using winrt::Windows::Foundation::AsyncStatus;
        try {
            check_hresult(apartment);
            if (!GraphicsCaptureSession::IsSupported()) return "Windows Graphics Capture is unavailable";
            SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
            MONITORINFO monitor{sizeof(MONITORINFO)};
            if (!GetMonitorInfoW(MonitorFromPoint(POINT{0, 0}, MONITOR_DEFAULTTOPRIMARY), &monitor))
                return "Cannot identify the primary display";

            const QSize displaySize(monitor.rcMonitor.right - monitor.rcMonitor.left,
                                    monitor.rcMonitor.bottom - monitor.rcMonitor.top);
            const auto identity = windowIdentity(window);
            if (window && matchingWindows(identity) > 1)
                return "Multiple windows have the same title and size. Resize or rename the requested window.";
            if (!window && matchingDisplays(displaySize) != 1)
                return "The primary display cannot be distinguished from a display of the same size.";

            const HINSTANCE module = GetModuleHandleW(nullptr);
            WNDCLASSW type{};
            type.lpfnWndProc = pickerHostProcedure;
            type.hInstance = module;
            type.lpszClassName = L"WpsRecorderDisplayPickerHost";
            type.hCursor = LoadCursor(nullptr, IDC_ARROW);
            type.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
            if (!RegisterClassW(&type) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
                return "Cannot register the capture consent window";
            PickerHost owner{CreateWindowExW(0, type.lpszClassName, L"wpsrecorder display consent",
                WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU, CW_USEDEFAULT, CW_USEDEFAULT, 390, 140,
                nullptr, nullptr, module, nullptr)};
            if (!owner.window || !CreateWindowExW(0, L"BUTTON",
                window ? L"Choose the requested window" : L"Choose the primary display",
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 16, 12, 330, 36, owner.window,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDOK)), module, nullptr))
                return "Cannot create the capture consent window";
            CreateWindowExW(0, L"STATIC",
                window ? L"In the picker, choose Share your window and select the same app."
                       : L"In the picker, choose Share your screen and select the primary display.",
                WS_CHILD | WS_VISIBLE | SS_LEFT, 16, 55, 340, 50, owner.window, nullptr, module, nullptr);
            ShowWindow(owner.window, SW_SHOWNORMAL);

            QDeadlineTimer deadline(90000);
            while (IsWindow(owner.window) && !GetWindowLongPtrW(owner.window, GWLP_USERDATA) &&
                   !deadline.hasExpired()) pumpPickerMessages();
            if (!IsWindow(owner.window) || deadline.hasExpired()) return "Display selection canceled or timed out";

            GraphicsCapturePicker picker;
            check_hresult(picker.as<IInitializeWithWindow>()->Initialize(owner.window));
            auto selection = picker.PickSingleItemAsync();
            while (selection.Status() == AsyncStatus::Started && IsWindow(owner.window) &&
                   !deadline.hasExpired()) pumpPickerMessages();
            if (selection.Status() == AsyncStatus::Started) selection.Cancel();
            if (selection.Status() == AsyncStatus::Canceled || deadline.hasExpired() || !IsWindow(owner.window))
                return "Display selection canceled or timed out";
            item = selection.GetResults();
            if (!item) return "No display selected";
            const auto selected = item.Size();
            const WindowIdentity picked{QString::fromWCharArray(item.DisplayName().c_str()),
                                        QSize(selected.Width, selected.Height)};
            if (window) {
                const auto current = windowIdentity(window);
                const bool matchingTitle = picked.title == current.title;
                if (current.title.isEmpty() || !matchingTitle || picked.size != current.size)
                    return QString("Choose the requested window in the Windows picker "
                                   "(title matches: %1; selected %2x%3, expected %4x%5)")
                        .arg(matchingTitle ? "yes" : "no").arg(selected.Width).arg(selected.Height)
                        .arg(current.size.width()).arg(current.size.height());
                if (matchingWindows(current) != 1)
                    return "Cannot identify the requested window uniquely";
            } else {
                const auto error = validatePrimaryPickerSelection(picked.size, displaySize,
                    matchingDisplays(displaySize), matchingWindows(picked) != 0);
                if (!error.isEmpty()) return error;
            }
            owner.close();
            if (afterConsent) {
                if (const auto error = afterConsent(); !error.isEmpty()) return error;
            }
            if (window && (!IsWindow(window) || IsIconic(window)))
                return "Restore the selected window before capture";
            DwmFlush();
            return startCapture(true);
        } catch (const hresult_error& error) {
            return captureError("Select capture target", error);
        }
    }

    QString startCapture(bool includeCursor) {
        if (!item) return "No authorized capture target";
        const char* operation = "Prepare D3D11 capture device";
        try {
            size = item.Size();
            item.Closed([flag = closed](const auto&, const auto&) { *flag = true; });
            check_hresult(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr,
                D3D11_CREATE_DEVICE_BGRA_SUPPORT, nullptr, 0, D3D11_SDK_VERSION, device.put(), nullptr, context.put()));
            com_ptr<IInspectable> inspectable;
            check_hresult(CreateDirect3D11DeviceFromDXGIDevice(device.as<IDXGIDevice>().get(), inspectable.put()));
            frameDevice = inspectable.as<IDirect3DDevice>();
            pool = Direct3D11CaptureFramePool::CreateFreeThreaded(frameDevice,
                DirectXPixelFormat::B8G8R8A8UIntNormalized, 2, size);
            session = pool.CreateCaptureSession(item);
            operation = "Start Windows Graphics Capture session";
            if (!includeCursor) session.IsCursorCaptureEnabled(false);
            session.StartCapture();
            return {};
        } catch (const hresult_error& error) {
            return captureError(operation, error);
        }
    }

    QString poll(QImage& image) {
        if (duplication) return pollDesktop(image);
        try {
            if (*closed) return "Capture target closed";
            auto frame = pool.TryGetNextFrame();
            if (!frame) return {};
            if (auto newer = pool.TryGetNextFrame()) frame = std::move(newer);
            const auto content = frame.ContentSize();
            if (content.Width != size.Width || content.Height != size.Height) {
                if (!targetWindow) return "Display size changed during recording";
                if (content.Width <= 0 || content.Height <= 0) return {};
                frame.Close();
                pool.Recreate(frameDevice, DirectXPixelFormat::B8G8R8A8UIntNormalized, 2, content);
                size = content;
                staging = nullptr;
                return {};
            }
            auto access = frame.Surface().as<::Windows::Graphics::DirectX::Direct3D11::IDirect3DDxgiInterfaceAccess>();
            com_ptr<ID3D11Texture2D> texture;
            check_hresult(access->GetInterface(__uuidof(ID3D11Texture2D), texture.put_void()));
            image = readTexture(texture.get(), QSize(size.Width, size.Height));
            return {};
        } catch (const hresult_error& error) {
            return captureError("Read Windows Graphics Capture frame", error);
        }
    }
};

VideoCapture::VideoCapture(bool interactive) : impl_(std::make_unique<Impl>(interactive)) {}
VideoCapture::~VideoCapture() = default;

QString VideoCapture::openTarget(const RecordingOptions& options, bool picker,
                                 const std::function<QString()>& afterConsent) {
    SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    const HWND window = reinterpret_cast<HWND>(options.windowId);
    if (options.target == "window" && (!IsWindow(window) || IsIconic(window)))
        return "Restore the selected window before capture";
    if (picker) return impl_->openWithPicker(window, afterConsent);
    return impl_->open(MonitorFromPoint(POINT{0, 0}, MONITOR_DEFAULTTOPRIMARY), window, options.target == "display");
}

bool VideoCapture::targetMinimized() const {
    return impl_->targetWindow && IsIconic(impl_->targetWindow);
}

bool VideoCapture::targetClosed() const {
    return *impl_->closed || (impl_->targetWindow && !IsWindow(impl_->targetWindow));
}

bool VideoCapture::usesDesktopDuplication() const { return bool(impl_->duplication); }

QString VideoCapture::openTestWindow(quintptr hwnd) {
    RecordingOptions options;
    options.target = "window";
    options.windowId = hwnd;
    return openTarget(options, false);
}

QString VideoCapture::openAuthorizedItem(const GraphicsCaptureItem& item) {
    impl_->item = item;
    return impl_->startCapture(false);
}

QString VideoCapture::poll(QImage& image) {
    image = QImage();
    return impl_->poll(image);
}
}
