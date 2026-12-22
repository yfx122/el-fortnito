#include <D3D11.h>
#include <d3d9types.h>
#include <Uxtheme.h>
#include <dwmapi.h>
#include <iostream>
#include <fstream>
#include <string>
#include <wrl/client.h>
#include <filesystem>
#include <vector>

#include "../imgui/imgui.h"
#include "../imgui/imgui_impl_dx11.h"
#include "../imgui/imgui_impl_win32.h"
#include "../imgui/imgui_internal.h"
#include "../driver/spoof.h"
#include "../other.h"

#include "menu_new/imgui_menu.h"
#include "menu_new/marble_shader.h"
#include "../actor/actor.h"

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "d3dcompiler.lib")

HWND hwnd;
RECT rc;

ImVec4 clear_color = ImVec4(0.45f, 0.55f, 0.60f, 0.f);

ID3D11Device* d3d_device;
ID3D11DeviceContext* d3d_device_ctx;
IDXGISwapChain* d3d_swap_chain;
ID3D11RenderTargetView* d3d_render_target;
D3DPRESENT_PARAMETERS d3d_present_params;

Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> g_marble_srv;
Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> g_backdrop_srv;
bool g_new_menu_ready = false;

namespace overlay {
    std::filesystem::path asset_directory() {
        std::wstring name(512, L'\0');
        for (;;) {
            DWORD length = GetModuleFileNameW(nullptr, name.data(), static_cast<DWORD>(name.size()));
            if (length == 0) return std::filesystem::path(L"assets");
            if (length < name.size()) {
                name.resize(length);
                return std::filesystem::path(name).parent_path() / L"assets";
            }
            name.resize(name.size() * 2);
        }
    }

    
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> load_pnm_texture(
        ID3D11Device* device, const std::filesystem::path& file) {
        std::ifstream in(file, std::ios::binary);
        if (!in) return nullptr;
        const auto next_token = [&]() -> std::string {
            std::string tok;
            in >> tok;
            while (!tok.empty() && tok[0] == '#') {
                std::string rest;
                std::getline(in, rest);
                in >> tok;
            }
            return tok;
        };
        const std::string magic = next_token();
        const bool color = (magic == "P3");
        if (!color && magic != "P2") return nullptr;
        const int width = std::stoi(next_token());
        const int height = std::stoi(next_token());
        const int max_value = std::stoi(next_token());
        if (width <= 0 || height <= 0 || width > 8192 || height > 8192 || max_value <= 0) return nullptr;

        std::vector<BYTE> rgba(static_cast<size_t>(width) * height * 4);
        for (size_t i = 0; i + 3 < rgba.size(); i += 4) {
            int rgb[3]{ 0, 0, 0 };
            const int channels = color ? 3 : 1;
            for (int c = 0; c < channels; c++) {
                int v = 0;
                if (!(in >> v)) return nullptr;
                rgb[c] = v * 255 / max_value;
            }
            if (!color) rgb[1] = rgb[2] = rgb[0];
            rgba[i] = static_cast<BYTE>(rgb[0]);
            rgba[i + 1] = static_cast<BYTE>(rgb[1]);
            rgba[i + 2] = static_cast<BYTE>(rgb[2]);
            rgba[i + 3] = 255;
        }

        D3D11_TEXTURE2D_DESC desc{};
        desc.Width = static_cast<UINT>(width);
        desc.Height = static_cast<UINT>(height);
        desc.MipLevels = desc.ArraySize = desc.SampleDesc.Count = 1;
        desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        desc.Usage = D3D11_USAGE_IMMUTABLE;
        desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        D3D11_SUBRESOURCE_DATA data{ rgba.data(), static_cast<UINT>(width) * 4, 0 };
        Microsoft::WRL::ComPtr<ID3D11Texture2D> texture;
        Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> view;
        if (FAILED(device->CreateTexture2D(&desc, &data, &texture))) return nullptr;
        if (FAILED(device->CreateShaderResourceView(texture.Get(), nullptr, &view))) return nullptr;
        return view;
    }

    void init_new_menu() {
        const auto assets = asset_directory();
        try {
            imgui::marble::initialize(d3d_device, d3d_device_ctx, assets / L"shaders" / L"marble.hlsl");
        } catch (...) {
        }
        g_marble_srv = load_pnm_texture(d3d_device, assets / L"marble.pgm");
        try {
            imgui::init(assets, reinterpret_cast<ImTextureID>(g_marble_srv.Get()),
                        reinterpret_cast<ImTextureID>(g_backdrop_srv.Get()));
            imgui::loadMenuSettings(assets.parent_path() / L"blehh.ini");
            g_new_menu_ready = true;
        } catch (...) {
            g_new_menu_ready = false;
        }
    }

	bool init() {
        DXGI_SWAP_CHAIN_DESC swap_chain_description;
        ZeroMemory(&swap_chain_description, sizeof(swap_chain_description));
        swap_chain_description.BufferCount = 2;
        swap_chain_description.BufferDesc.Width = 0;
        swap_chain_description.BufferDesc.Height = 0;
        swap_chain_description.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        swap_chain_description.BufferDesc.RefreshRate.Numerator = 60;
        swap_chain_description.BufferDesc.RefreshRate.Denominator = 1;
        swap_chain_description.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
        swap_chain_description.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        swap_chain_description.OutputWindow = globals.window_handle;
        swap_chain_description.SampleDesc.Count = 1;
        swap_chain_description.SampleDesc.Quality = 0;
        swap_chain_description.Windowed = 1;
        swap_chain_description.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
		

        D3D_FEATURE_LEVEL d3d_feature_lvl;

        const D3D_FEATURE_LEVEL d3d_feature_array[2] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0, };

        HRESULT hr = D3D11CreateDeviceAndSwapChain(NULL, D3D_DRIVER_TYPE_HARDWARE, NULL, 0, d3d_feature_array, 2, D3D11_SDK_VERSION, &swap_chain_description, &d3d_swap_chain, &d3d_device, &d3d_feature_lvl, &d3d_device_ctx);
        if (FAILED(hr) || !d3d_swap_chain || !d3d_device) {
            return false;
        }

        ID3D11Texture2D* pBackBuffer;

        d3d_swap_chain->GetBuffer(0, IID_PPV_ARGS(&pBackBuffer));

        d3d_device->CreateRenderTargetView(pBackBuffer, NULL, &d3d_render_target);

        pBackBuffer->Release();

        IMGUI_CHECKVERSION();
        ImGui::CreateContext();

        ImGuiIO& io = ImGui::GetIO();
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
        io.IniFilename = nullptr;

        ImGui::StyleColorsDark();

        ImGui_ImplWin32_Init(globals.window_handle);
        ImGui_ImplDX11_Init(d3d_device, d3d_device_ctx);

        init_new_menu();

        d3d_device->Release();

        return true;
	}

    auto hijack() -> bool {
        globals.window_handle = LI_FN(FindWindowA)(("Chrome_WidgetWin_1"), ("Discord Overlay"));

        if (!globals.window_handle) {
            MessageBoxA(0, "Enable discord overlay (or open cheat ingame if u already have discord open)", "", MB_ICONINFORMATION);
            return false;
        }

        LONG exStyle = GetWindowLong(globals.window_handle, GWL_EXSTYLE);
        exStyle |= WS_EX_LAYERED | WS_EX_TRANSPARENT;
        SetWindowLong(globals.window_handle, GWL_EXSTYLE, exStyle);

        SPOOF_CALL(SetLayeredWindowAttributes)(globals.window_handle, RGB(0, 0, 0), 255, LWA_ALPHA);

        MARGINS margin = { -1 };
        SPOOF_CALL(DwmExtendFrameIntoClientArea)(globals.window_handle, &margin);

        SPOOF_CALL(ShowWindow)(globals.window_handle, SW_SHOW);
        SPOOF_CALL(UpdateWindow)(globals.window_handle);
        SPOOF_CALL(ShowWindow)(globals.window_handle, SW_HIDE);

        return true;
    }

    void menu_loop() {
        if (g_new_menu_ready) {
            imgui::render();
        }
    }

    void draw() {
        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        
        
        
        menu_loop();
        actor_loop();

        ImGui::Render();

        D3D11_RASTERIZER_DESC rasterizer_desc = {};
        rasterizer_desc.MultisampleEnable = TRUE;
        rasterizer_desc.AntialiasedLineEnable = TRUE;
        ID3D11RasterizerState* rasterizer_state = nullptr;
        d3d_device->CreateRasterizerState(&rasterizer_desc, &rasterizer_state);
        d3d_device_ctx->RSSetState(rasterizer_state);

        const float clear_color_with_alpha[4] = {
           clear_color.x * clear_color.w,
           clear_color.y * clear_color.w,
           clear_color.z * clear_color.w,
           clear_color.w 
        };

        d3d_device_ctx->OMSetRenderTargets(1, &d3d_render_target, nullptr);
        d3d_device_ctx->ClearRenderTargetView(d3d_render_target, clear_color_with_alpha);

        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

        d3d_swap_chain->Present(0, 0);

        if (rasterizer_state)
        {
            rasterizer_state->Release();
        }
    }

    bool render() {
        MSG msg = { NULL };
        ZeroMemory(&msg, sizeof(MSG));

        while (msg.message != WM_QUIT)
        {

            UpdateWindow(globals.window_handle);
            ShowWindow(globals.window_handle, SW_SHOW);

            if (PeekMessageA(&msg, globals.window_handle, 0, 0, PM_REMOVE))
            {
                TranslateMessage(&msg);
                DispatchMessage(&msg);
            }

            ImGuiIO& io = ImGui::GetIO();
            io.DeltaTime = 1.0f / 60.0f;


            POINT p_cursor;
            GetCursorPos(&p_cursor);
            io.MousePos.x = p_cursor.x;
            io.MousePos.y = p_cursor.y;

            if (GetAsyncKeyState(VK_LBUTTON)) {
                io.MouseDown[0] = true;
                io.MouseClicked[0] = true;
                io.MouseClickedPos[0].x = io.MousePos.x;
                io.MouseClickedPos[0].y = io.MousePos.y;
            }
            else
                io.MouseDown[0] = false;

            draw();
        }

        if (g_new_menu_ready) imgui::shutdown();
        imgui::marble::shutdown();
        ImGui_ImplDX11_Shutdown();
        ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext();

        DestroyWindow(globals.window_handle);

        return true;
    }
	void start() {
        if (!hijack()) return;
        if (!init()) return;

        render();
	}
}