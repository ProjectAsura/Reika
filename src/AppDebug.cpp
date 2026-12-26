//-----------------------------------------------------------------------------
// File : AppDebug.cpp
// Desc : Debug Drawer For Renderer Application.
// Copyright(c) Project Asura. All right reserved.
//-----------------------------------------------------------------------------

//-----------------------------------------------------------------------------
// Includes
//-----------------------------------------------------------------------------
#include <App.h>
#if REIKA_IS_DEVELOP
#include <edit/asdxGuiMgr.h>
#include <fnd/asdxMisc.h>
#include <imgui.h>
#include <ImGuizmo.h>
#include <ImRing.h>


//-----------------------------------------------------------------------------
//      キー処理です.
//-----------------------------------------------------------------------------
void RendererApp::OnKey(const base::KeyEventArgs& args)
{
    asdx::GuiMgr::Instance().OnKey(args.KeyCode, args.IsKeyDown, args.IsAltDown);
}

//-----------------------------------------------------------------------------
//      マウス処理です.
//-----------------------------------------------------------------------------
void RendererApp::OnMouse(const base::MouseEventArgs& args)
{
    asdx::GuiMgr::Instance().OnMouse(args.X, args.Y, args.WheelDelta, args.IsDownL, args.IsDownM, args.IsDownR);
}

//-----------------------------------------------------------------------------
//      タイピング処理です.
//-----------------------------------------------------------------------------
void RendererApp::OnTyping(uint32_t keyCode)
{
    asdx::GuiMgr::Instance().OnTyping(keyCode);
}

//-----------------------------------------------------------------------------
//      デバッグ描画処理です.
//-----------------------------------------------------------------------------
void RendererApp::RenderDebug()
{
    // ImGuiフレーム開始処理.
    asdx::GuiMgr::Instance().Update(m_Width, m_Height);


    auto w = 200.0f;
    auto h = 70.0f;
    ImGui::SetNextWindowPos(ImVec2(10, float(m_Height) - h - 10));
    ImGui::SetNextWindowSize(ImVec2(w, h));
    if (ImGui::Begin(ASDX_U8("フレーム情報"), nullptr, ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoTitleBar))
    {
        auto sec = m_Timer.GetRelativeSec();
        ImGui::Text(ASDX_U8("FPS    : %.3f"), GetFPS());
        ImGui::Text(ASDX_U8("Frame  : %ld"), GetFrameCount());
        ImGui::Text(ASDX_U8("Render : %.2lf[sec]"), sec);

        ImGui::End();
    }

}
#endif//REIKA_IS_DEVELOP
