//-----------------------------------------------------------------------------
// File : main.cpp
// Desc : Main Entry Point.
// Copyright(c) Project Asura. All right reserved.
//-----------------------------------------------------------------------------

//-----------------------------------------------------------------------------
// Includes
//-----------------------------------------------------------------------------
#include <App.h>


extern "C" { __declspec(dllexport) extern const UINT D3D12SDKVersion = 621;}
extern "C" { __declspec(dllexport) extern const char* D3D12SDKPath = ".\\D3D12\\"; }

//-----------------------------------------------------------------------------
//      メインエントリーポイントです.
//-----------------------------------------------------------------------------
int main(int argc, char** argv)
{
    RendererApp::Config config = {};
    config.Width            = 1920;
    config.Height           = 1080;
    config.RenderingTimeSec = 179.9;
    config.FPS              = 24.0;
    config.AnimationTimeSec = 10.0;

    return RendererApp(config).Run();
}