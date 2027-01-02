//-----------------------------------------------------------------------------
// File : App.cpp
// Desc : Renderer Application.
// Copyright(c) Project Asura. All right reserved.
//-----------------------------------------------------------------------------

//-----------------------------------------------------------------------------
// Includes
//-----------------------------------------------------------------------------
#include <fnd/asdxLogger.h>
#include <fnd/asdxFileIO.h>
#include <fnd/asdxMisc.h>
#include <fnd/asdxPath.h>
#include <fnd/asdxMath.h>
#include <fnd/asdxStopWatch.h>
#include <gfx/asdxDevice.h>
#include <gfx/asdxTextureManager.h>
#include <gfx/asdxModelManager.h>
#include <gfx/asdxLegacyBarrier.h>
#include <gfx/asdxPipelineState.h>
#include <gfx/asdxPresetState.h>
#include <App.h>

#if REIKA_IS_DEVELOP
#include "../external/asdx12/external/imgui/imgui.h"
#include <edit/asdxGuiMgr.h>
#include <gfx/asdxShaderCompiler.h>
#include <gfx/asdxScopedMarker.h>
#endif// REIKA_IS_DEVELOP


///////////////////////////////////////////////////////////////////////////////
// RendererApp class
///////////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------------
//      コンストラクタです.
//-----------------------------------------------------------------------------
RendererApp::RendererApp(const Config& config)
: base::App(L"Reika", config.Width, config.Height, nullptr, nullptr, nullptr)
{
    m_SwapChainFormat    = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
    m_DepthStencilFormat = DXGI_FORMAT_D32_FLOAT;

    m_DeviceDesc.MaxShaderResourceCount = 8192;
    m_DeviceDesc.MaxSamplerCount        = 128;
    m_DeviceDesc.MaxColorTargetCount    = 256;
    m_DeviceDesc.MaxDepthTargetCount    = 256;
    m_DeviceDesc.MaxCpuResourceCount    = 8192;

    m_Config = config;
    m_AllowTearing = true;

#if REIKA_IS_RELEASE
    m_CreateWindow = false;

    m_DeviceDesc.EnableBreakOnError   = false;
    m_DeviceDesc.EnableBreakOnWarning = false;
    m_DeviceDesc.EnableDRED           = false;
    m_DeviceDesc.EnableDebug          = false;
    m_DeviceDesc.EnableCapture        = false;
    m_DeviceDesc.EnableDumpFile       = false;
#else

    m_DeviceDesc.EnableBreakOnError   = true;
    m_DeviceDesc.EnableDRED           = true;
    m_DeviceDesc.EnableDumpFile       = true;

    #if ASDX_DEBUG
        m_DeviceDesc.EnableDebug   = true;
        m_DeviceDesc.EnableCapture = false;
    #else
        m_DeviceDesc.EnableDebug   = false;
        m_DeviceDesc.EnableCpature = false;
    #endif
#endif
}

//-----------------------------------------------------------------------------
//      初期化処理です.
//-----------------------------------------------------------------------------
bool RendererApp::OnInit()
{
    asdx::StopWatch timer;
    timer.Start();
    printf_s("Initializing... ");

    auto pDevice = asdx::GetD3D12Device();

    auto pCmd = m_GfxCmdList.Reset();

    // DXRが使用可能かどうかチェック.
    if (!asdx::IsSupportDXR())
    {
        ELOGA("Error : DirectX Ray Tracing is not supported.");
        return false;
    }

    // Shader Model 6.6 以降対応かどうかチェック.
    {
        auto shaderModel = asdx::GetShaderModel();
        if (shaderModel < D3D_SHADER_MODEL_6_6)
        {
            ELOGA("Error : Shader Model 6.6 is not supported.");
            return false;
        }
    }

    // フレームキャプチャー初期化.
    if (!m_FrameCapture.Init(m_Config.Width, m_Config.Height))
    {
        ELOGA("Error : FrameCapture::Init() Failed.");
        return false;
    }

#if REIKA_IS_DEVELOP
    // GUIマネージャ初期化.
    if (!asdx::GuiMgr::Instance().Init(
        pCmd,
        m_hWnd,
        m_Width,
        m_Height,
        m_SwapChainFormat))
    {
        ELOGA("Error : GuiMgr::Init() Failed.");
        return false;
    }
#endif

    // テクスチャマネージャ初期化.
    if (!asdx::TextureManager::Instance().Init())
    {
        ELOGA("Error : TextureManager::Init() Failed.");
        return false;
    }

    // マテリアルマネージャー初期化.
    if (!asdx::MaterialManager::Instance().Init())
    {
        ELOGA("Error : MaterialManager::Init() Failed.");
        return false;
    }

    // モデルマネージャ初期化.
    if (!asdx::ModelManager::Instance().Init())
    {
        ELOGA("Error : ModelManager::Init() Failed.");
        return false;
    }

    // 出力用ターゲット
    {
        asdx::TargetDesc desc = {};
        desc.Dimension          = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
        desc.Width              = m_Config.Width;
        desc.Height             = m_Config.Height;
        desc.DepthOrArraySize   = 1;
        desc.Format             = DXGI_FORMAT_R8G8B8A8_UNORM;
        desc.MipLevels          = 1;
        desc.SampleDesc         = { 1, 0 };
        desc.InitState          = D3D12_RESOURCE_STATE_UNORDERED_ACCESS;

        if (!m_FinalTarget.Init(&desc))
        {
            ELOGA("Error : CaptureTarget Init Failed.");
            return false;
        }
        REIKA_DEBUG_CODE(m_FinalTarget.SetName(L"FinalTarget"));
    }

    {
        auto path = REIKA_RESOURCE_DIR("models/plane.mdb");
        m_Plane = asdx::ModelManager::Instance().GetOrCreate(path);
        assert(m_Plane.IsValid());
    }

    {
        auto path = REIKA_RESOURCE_DIR("models/dosei_quad.mdb");
        m_Dosei = asdx::ModelManager::Instance().GetOrCreate(path);
        assert(m_Dosei.IsValid());
    }

    m_RayTracingContext.AddModel(m_Plane);
    m_RayTracingContext.AddModel(m_Dosei);

    //==============================================================

    // レンダーターゲットをクリア.
    {
        FLOAT clearColor[] = { 0.0f, 0.0f, 0.0f, 1.0f };

        m_FinalTarget.ChangeState(pCmd, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
        auto handleCPU = m_FinalTarget.GetClearCpuHandleUAV();
        auto handleGPU = m_FinalTarget.GetGpuHandleUAV();
        pCmd->ClearUnorderedAccessViewFloat(handleGPU, handleCPU, m_FinalTarget.GetResource(), clearColor, 0, nullptr);
    }

    // 高速化機構のビルド.
    {
        asdx::StopWatch timer;
        timer.Start();
        m_RayTracingContext.Build(pCmd);
        REIKA_DEBUG_CODE(m_RayTracingContext.SetName(L"RayTracingContext"));
        timer.End();
        printf_s("RayTracingContext Build Time %lf[msec]", timer.GetElapsedMsec());
    }

    // コマンドの記録を終了.
    pCmd->Close();

    // セットアップコマンド実行.
    {
        ID3D12CommandList* pCmds[] = { pCmd };

        // グラフィックスキューを取得.
        auto pGraphicsQueue = asdx::GetGraphicsQueue();

        // コマンドを実行.
        pGraphicsQueue->Execute(_countof(pCmds), pCmds);

        // 待機点を発行.
        m_FrameWaitPoint = pGraphicsQueue->Signal();

        // 完了を待機.
        pGraphicsQueue->Sync(m_FrameWaitPoint);
    }

    #if REIKA_IS_DEVELOP
    // シェーダファイル監視.
    {
        // インクルードディレクトリ.
        std::vector<std::string> includeDirs;
        includeDirs.push_back("../res/shaders");
        includeDirs.push_back("../external/asdx12/res/shaders");

        // 監視ディレクトリ.
        std::vector<std::string> dirs;
        dirs.push_back("../res/shaders");
        dirs.push_back("../external/asdx12/res/shaders");

        // パイプラインステート監視初期化.
        if (!asdx::InitPipelineStateWatcher(dirs, includeDirs))
        {
            ELOGA("Error : PipelineStateWatcher INit Failed.");
            return false;
        }
    }
    #endif

    // 1フレームにかけられる時間を求める.
    auto totalFrames = double(m_Config.FPS * m_Config.AnimationTimeSec);
    m_OneFrameTime = (m_Config.RenderingTimeSec - m_Timer.GetRelativeSec()) / totalFrames;

    timer.End();
    printf_s("done ! --- %lf[msec]\n", timer.GetElapsedMsec());
    return true;
}

//-----------------------------------------------------------------------------
//      終了処理です.
//-----------------------------------------------------------------------------
void RendererApp::OnTerm()
{
    asdx::StopWatch timer;
    timer.Start();

    m_Dosei.Reset();
    m_Plane.Reset();

    m_RayTracingContext.Reset();

    // レンダーターゲット解放.
    m_FinalTarget.Term();

    // フレームキャプチャー終了処理.
    if (m_FrameCapture.HasPendingCapture() && m_FrameWaitPoint.IsValid())
    {
        asdx::GetGraphicsQueue()->Sync(m_FrameWaitPoint);
        m_FrameCapture.ProcessPendingCapture();
    }
    m_FrameCapture.Term();

#if REIKA_IS_DEVELOP
    // GUIマネージャ終了処理.
    asdx::GuiMgr::Instance().Term();

    // パイプラインステート監視終了.
    asdx::TermPipelineStateWatcher();
#endif

    // モデルマネージャ終了.
    asdx::ModelManager::Instance().Term();

    // マテリアルマネージャ終了.
    asdx::MaterialManager::Instance().Term();

    // テクスチャマネージャ終了.
    asdx::TextureManager::Instance().Term();

    // 非同期ファイルIO終了.
    asdx::TermAsyncFileIO();

    timer.End();
    printf_s("Terminate Process ... done! %lf[msec]\n", timer.GetElapsedMsec());
    printf_s("Total Time        ... %lf[sec]\n", m_Timer.GetRelativeSec());
}

//-----------------------------------------------------------------------------
//      フレーム遷移処理です.
//-----------------------------------------------------------------------------
void RendererApp::OnFrameMove(const base::FrameEventArgs& args)
{
#if REIKA_IS_DEVELOP
    // GUI描画.
    RenderDebug();

    ChangeFrame(GetFrameCount());
#else
    // 終了時間を超えた場合.
    if (args.AppTimeSec >= m_Config.RenderingTimeSec)
    {
        // 総フレーム数を求める.
        auto totalFrame = uint32_t(m_Config.FPS * m_Config.AnimationTimeSec);

        // フレーム数が足りない場合.
        if (m_FrameCapture.GetFrameIndex() <= totalFrame)
        { m_FrameCapture.RequestCapture(); }

        ILOGA("Rendering Finished.");

        // 終了リクエスト.
        PostQuitMessage(0);
        m_EndRequest = true;

        // おしまい.
        return;
    }

    m_FrameElapsedTime += args.ElapsedTimeSec;

    // 動画1フレームの切り替え時間を超えたかどうか.
    if (m_FrameElapsedTime >= m_OneFrameTime && GetFrameCount() > 0)
    {
        // キャプチャーリクエストを発行.
        m_FrameCapture.RequestCapture();

        // 1フレーム分が終わったのでリセット.
        m_FrameElapsedTime = 0.0;

        // 残りのフレーム数を求める.
        auto restFrames = double(m_Config.FPS * m_Config.AnimationTimeSec - (m_FrameCapture.GetFrameIndex() - 1));

        // 1フレーム分の描画にかける時間を調整.
        m_OneFrameTime = (m_Config.RenderingTimeSec - m_Timer.GetRelativeSec()) / restFrames;

        // フレーム切り替え処理実行.
        ChangeFrame(m_FrameCapture.GetFrameIndex());
    }
#endif
}

//-----------------------------------------------------------------------------
//      フレーム切り替え処理.
//-----------------------------------------------------------------------------
void RendererApp::ChangeFrame(uint32_t frameIndex)
{
    // 定数バッファ更新.


    // カメラデータ更新.
}

//-----------------------------------------------------------------------------
//      フレーム描画処理です.
//-----------------------------------------------------------------------------
void RendererApp::OnFrameRender(const base::FrameEventArgs& args)
{
    // 終了フラグが立っていたら処理しない.
    if (m_EndRequest)
        return;

    auto idx = GetCurrentBackBufferIndex();

    // コマンド記録開始.
    auto pCmd = m_GfxCmdList.Reset();


    // レイトレーシング.
    {
    }

    // デノイズ処理.
    {
    }

    // トーンマップ処理.
    {
    }

    // テンポラルAA処理.
    {
    }

    // 画像出力用ターゲットにコピー.
    {
        REIKA_DEBUG_CODE(asdx::ScopedMarker marker(pCmd, "ReadBack"));

        m_FinalTarget.ChangeState(pCmd, D3D12_RESOURCE_STATE_COPY_SOURCE);
        m_FrameCapture.RecordReadback(pCmd, m_FinalTarget.GetResource());
    }

    if (m_CreateWindow)
    {
        m_ColorTarget[idx].ChangeState(pCmd, D3D12_RESOURCE_STATE_RENDER_TARGET);

        auto handleRTV = m_ColorTarget[idx].GetCpuHandleRTV();
        auto handleDSV = m_DepthTarget.GetCpuHandleDSV();
        pCmd->OMSetRenderTargets(1, &handleRTV, FALSE, &handleDSV);
        pCmd->ClearRenderTargetView(handleRTV, m_ClearColor, 0, nullptr);
        pCmd->ClearDepthStencilView(handleDSV, D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, nullptr);
        pCmd->RSSetViewports(1, &m_Viewport);
        pCmd->RSSetScissorRects(1, &m_ScissorRect);

        #if REIKA_IS_DEVELOP
        {
            // ImGui描画処理.
            asdx::GuiMgr::Instance().Draw(pCmd);
        }
        #endif//REIKA_IS_DEVELOP

        m_ColorTarget[idx].ChangeState(pCmd, D3D12_RESOURCE_STATE_PRESENT);
    }


    // コマンド記録終了.
    pCmd->Close();

    // コマンドを実行.
    {
        ID3D12CommandList* pCmds[] = { pCmd };

        auto pGraphicsQueue = asdx::GetGraphicsQueue();

        // 前フレームの描画の完了を待機.
        if (m_FrameWaitPoint.IsValid())
        { pGraphicsQueue->Sync(m_FrameWaitPoint); }

        #if REIKA_IS_RELEASE
        {
            // 完了フレームを上書きするコマンドを投入する前に，予約済み画像を CPU へコピーする.
            m_FrameCapture.ProcessPendingCapture();
        }
        #endif

        // コマンドを実行.
        pGraphicsQueue->Execute(_countof(pCmds), pCmds);

        // 待機点を発行.
        m_FrameWaitPoint = pGraphicsQueue->Signal();
    }

    #if REIKA_IS_RELEASE
    {
        // サブミット後処理.
        m_FrameCapture.OnFrameSubmitted();
    }
    #endif

    // 画面に表示.
    Present(0);

    // フレーム同期.
    asdx::FrameSync();
}

//-----------------------------------------------------------------------------
//      リサイズ処理です.
//-----------------------------------------------------------------------------
void RendererApp::OnResize(const base::ResizeEventArgs& args)
{
    ASDX_UNUSED(args);
}
