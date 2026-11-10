#include "video_capture.h"
#include <QtCore/QDeadlineTimer>
#include <windows.h>
#include <shobjidl_core.h>
#include <dwmapi.h>
#include <d3d11.h>
#include <dxgi.h>
#include <roapi.h>
#include <windows.graphics.capture.interop.h>
#include <windows.graphics.directx.direct3d11.interop.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Graphics.Capture.h>
#include <winrt/Windows.Graphics.DirectX.Direct3D11.h>
#include <atomic>
#include <cstring>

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
}

struct VideoCapture::Impl {
    explicit Impl(bool interactive)
        : apartment(RoInitialize(interactive ? RO_INIT_SINGLETHREADED : RO_INIT_MULTITHREADED)) {}
    const HRESULT apartment;
    com_ptr<ID3D11Device> device;
    com_ptr<ID3D11DeviceContext> context;
    com_ptr<ID3D11Texture2D> staging;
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

    QString open(HMONITOR monitor, HWND window) {
        targetWindow = window;
        const char* operation = "Initialize Windows Graphics Capture";
        try {
            if (apartment != RPC_E_CHANGED_MODE) check_hresult(apartment);
            if (!GraphicsCaptureSession::IsSupported()) return "Windows Graphics Capture is unavailable";
            auto factory = get_activation_factory<GraphicsCaptureItem, IGraphicsCaptureItemInterop>();
            operation = window ? "Create capture item for window" : "Create capture item for monitor";
            if (window)
                check_hresult(factory->CreateForWindow(window, guid_of<IGraphicsCaptureItem>(), put_abi(item)));
            else
                check_hresult(factory->CreateForMonitor(monitor, guid_of<IGraphicsCaptureItem>(), put_abi(item)));
            return startCapture(true);
        } catch (const hresult_error& error) {
            return captureError(operation, error);
        }
    }

    QString openWithPicker(HWND window) {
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
                WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU, CW_USEDEFAULT, CW_USEDEFAULT, 390, 110,
                nullptr, nullptr, module, nullptr)};
            if (!owner.window || !CreateWindowExW(0, L"BUTTON",
                window ? L"Choose the requested window" : L"Choose the primary display",
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 16, 12, 330, 36, owner.window,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDOK)), module, nullptr))
                return "Cannot create the capture consent window";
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
            } else if (picked.size != displaySize || matchingDisplays(displaySize) != 1 ||
                       matchingWindows(picked) != 0) {
                return "Choose the entire primary display in the Windows picker";
            }
            owner.close();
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
            if (!staging) {
                D3D11_TEXTURE2D_DESC description{};
                texture->GetDesc(&description);
                description.Usage = D3D11_USAGE_STAGING;
                description.BindFlags = 0;
                description.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
                description.MiscFlags = 0;
                check_hresult(device->CreateTexture2D(&description, nullptr, staging.put()));
            }
            QImage copy(size.Width, size.Height, QImage::Format_RGB32);
            if (copy.isNull()) return "Cannot allocate captured frame";
            context->CopyResource(staging.get(), texture.get());
            D3D11_MAPPED_SUBRESOURCE mapped{};
            check_hresult(context->Map(staging.get(), 0, D3D11_MAP_READ, 0, &mapped));
            for (int row = 0; row < size.Height; ++row) {
                const auto* source = static_cast<const unsigned char*>(mapped.pData) + size_t(row) * mapped.RowPitch;
                std::memcpy(copy.scanLine(row), source, size_t(copy.bytesPerLine()));
            }
            context->Unmap(staging.get(), 0);
            image = std::move(copy);
            return {};
        } catch (const hresult_error& error) {
            return captureError("Read Windows Graphics Capture frame", error);
        }
    }
};

VideoCapture::VideoCapture(bool interactive) : impl_(std::make_unique<Impl>(interactive)) {}
VideoCapture::~VideoCapture() = default;

QString VideoCapture::openTarget(const RecordingOptions& options, bool picker) {
    SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    const HWND window = reinterpret_cast<HWND>(options.windowId);
    if (options.target == "window" && (!IsWindow(window) || IsIconic(window)))
        return "Restore the selected window before capture";
    if (picker) return impl_->openWithPicker(window);
    return impl_->open(MonitorFromPoint(POINT{0, 0}, MONITOR_DEFAULTTOPRIMARY), window);
}

bool VideoCapture::targetMinimized() const {
    return impl_->targetWindow && IsIconic(impl_->targetWindow);
}

bool VideoCapture::targetClosed() const {
    return *impl_->closed || (impl_->targetWindow && !IsWindow(impl_->targetWindow));
}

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
