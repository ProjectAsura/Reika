//-----------------------------------------------------------------------------
// File : AppDebug.cpp
// Desc : Debug Drawer For Renderer Application.
// Copyright(c) Project Asura. All right reserved.
//-----------------------------------------------------------------------------

//-----------------------------------------------------------------------------
// Includes
//-----------------------------------------------------------------------------
#include <App.h>
#if ASDX_DEBUG
#include <edit/asdxGuiMgr.h>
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
}
#endif//ASDX_DEBUG
