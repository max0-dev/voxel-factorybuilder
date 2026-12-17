#include "DevApp.h"
#include "voxfab/App/Window.h"
#include "voxfab/Rendering/OpenGL/GLStaticMesh.h"
#include "voxfab/Input/InputManager.h"
#include <cmath>
#include <imgui.h>
#include <imgui_internal.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <limits>

using namespace VoxfabDev;
using namespace VoxfabCore;

static float cubeVertices[] = {
    -0.5f, -0.5f, -0.5f, // 0
     0.5f, -0.5f, -0.5f, // 1
     0.5f,  0.5f, -0.5f, // 2
    -0.5f,  0.5f, -0.5f, // 3
    -0.5f, -0.5f,  0.5f, // 4
     0.5f, -0.5f,  0.5f, // 5
     0.5f,  0.5f,  0.5f, // 6
    -0.5f,  0.5f,  0.5f, // 7
};

static unsigned int cubeIndices[] = {
    1, 2, 6,  1, 6, 5,  // +X
    4, 7, 3,  4, 3, 0,  // -X
    3, 7, 6,  3, 6, 2,  // +Y
    4, 0, 1,  4, 1, 5,  // -Y
    5, 6, 7,  5, 7, 4,  // +Z
    0, 3, 2,  0, 2, 1,  // -Z
};

void DevApp::Update(double dt) {
    mCamera.OnUpdate(dt);

	const auto& pos = mCamera.GetPosition();
	int chunk_x = std::floor((pos.x / CHUNK_SIZE_X));
	int chunk_y = std::floor((pos.y / CHUNK_SIZE_Y));
	int chunk_z = std::floor((pos.z / CHUNK_SIZE_Z));

	mVoxelMap.UpdateCenter(chunk_x, chunk_y, chunk_z);
	mVoxelMap.OnUpdate();
}

void DevApp::Render() {    
    glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    
    RenderScene();
    
    RenderUI();
}
void VoxfabDev::DevApp::RenderScene() {
    
    mCamera.UpdateViewMatrix();
    mVoxelShader.Bind();
    mVoxelShader.Set("view", mCamera.GetViewMatrix());
    mVoxelShader.Set("proj", mCamera.GetProjectionMatrix());
    mVoxelShader.Set("color", glm::vec3(1.0, 1.0, 1.0));

    for(const auto& chunk : mVoxelMap.GetDrawList()) {
        mVoxelShader.Set("model", chunk->modelMatrix);
        chunk->mesh->GetVAO().Bind();
        chunk->mesh->GetEBO().Bind();
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        glDrawElements(GL_TRIANGLES, chunk->mesh->GetEBO().GetCount(), GL_UNSIGNED_INT, 0);
    }

}
void VoxfabDev::DevApp::RenderUI() {

    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    ImGuiID dockspace_id = ImGui::GetID("My Dockspace");
    ImGuiViewport* viewport = ImGui::GetMainViewport();

    if (ImGui::DockBuilderGetNode(dockspace_id) == nullptr)
    {
        ImGui::DockBuilderAddNode(dockspace_id, ImGuiDockNodeFlags_DockSpace);
        ImGui::DockBuilderSetNodeSize(dockspace_id, viewport->Size);
        ImGuiID dock_id_left = 0;
        ImGuiID dock_id_main = dockspace_id;
        ImGui::DockBuilderSplitNode(dock_id_main, ImGuiDir_Left, 0.20f, &dock_id_left, &dock_id_main);
        ImGuiID dock_id_left_top = 0;
        ImGuiID dock_id_left_bottom = 0;
        ImGui::DockBuilderSplitNode(dock_id_left, ImGuiDir_Up, 0.50f, &dock_id_left_top, &dock_id_left_bottom);
        ImGui::DockBuilderDockWindow("Game", dock_id_main);
        ImGui::DockBuilderDockWindow("Properties", dock_id_left_top);
        ImGui::DockBuilderDockWindow("Scene", dock_id_left_bottom);
        ImGui::DockBuilderFinish(dockspace_id);
    }

    ImGui::DockSpaceOverViewport(dockspace_id, viewport, ImGuiDockNodeFlags_PassthruCentralNode);

    ImGui::Begin("Debug Window");
    ImGui::Text("FPS:%d", static_cast<int>(1.0 / GetDeltaTime()));
	ImGui::Text("Chunk register:%llu", mVoxelMap.GetChunkRegister()->size());
	ImGui::Text("Scheduled Chunks:%llu", mVoxelMap.GetScheduledChunks()->size());
	ImGui::Text("Draw list:%llu", mVoxelMap.GetDrawList()->size());
	ImGui::End();

    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

static ImVec4 Hex(unsigned int rgb, float a = 1.0f)
{
	return ImVec4(((rgb >> 16) & 0xFF) / 255.0f,
		((rgb >> 8) & 0xFF) / 255.0f,
		(rgb & 0xFF) / 255.0f, a);
}

VoxfabDev::DevApp::DevApp() : mVoxelShader("res/shaders/voxel.vert", "res/shaders/voxel.frag") {
    VoxfabCore::InputManager::SetCursorMode(CursorMode::Hidden);
    mWindow->SetVSync(false);
    mCamera.UpdateProjectionMatrix(mWindow->GetWidth(), mWindow->GetHeight());

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    assert(ImGui::GetCurrentContext() != nullptr);
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    
	ImGuiStyle& s = ImGui::GetStyle();

    // VS like dark theme
	
	s.WindowRounding = 0.0f;
	s.ChildRounding = 0.0f;
	s.FrameRounding = 2.0f;
	s.PopupRounding = 0.0f;
	s.ScrollbarRounding = 0.0f;
	s.GrabRounding = 2.0f;
	s.TabRounding = 0.0f;
	s.WindowBorderSize = 1.0f;
	s.FrameBorderSize = 0.0f;
	s.PopupBorderSize = 1.0f;
	s.WindowPadding = ImVec2(8, 8);
	s.FramePadding = ImVec2(6, 4);
	s.ItemSpacing = ImVec2(8, 5);
	s.ScrollbarSize = 14.0f;
	s.WindowTitleAlign = ImVec2(0.0f, 0.5f);

	ImVec4* c = s.Colors;

	// Text
	c[ImGuiCol_Text] = Hex(0xF1F1F1);
	c[ImGuiCol_TextDisabled] = Hex(0x6D6D6D);
	c[ImGuiCol_TextSelectedBg] = Hex(0x264F78);

	// Backgrounds
	c[ImGuiCol_WindowBg] = Hex(0x1E1E1E);
	c[ImGuiCol_ChildBg] = Hex(0x1E1E1E);
	c[ImGuiCol_PopupBg] = Hex(0x252526);
	c[ImGuiCol_MenuBarBg] = Hex(0x2D2D30);

	// Borders
	c[ImGuiCol_Border] = Hex(0x3F3F46);
	c[ImGuiCol_BorderShadow] = Hex(0x000000, 0.0f);

	// Title bar
	c[ImGuiCol_TitleBg] = Hex(0x252526);
	c[ImGuiCol_TitleBgActive] = Hex(0x2D2D30);
	c[ImGuiCol_TitleBgCollapsed] = Hex(0x252526);

	// Inputs (text boxes, combos, drags)
	c[ImGuiCol_FrameBg] = Hex(0x333337);
	c[ImGuiCol_FrameBgHovered] = Hex(0x3E3E42);
	c[ImGuiCol_FrameBgActive] = Hex(0x47474C);

	// Buttons
	c[ImGuiCol_Button] = Hex(0x3C3C3C);
	c[ImGuiCol_ButtonHovered] = Hex(0x505050);
	c[ImGuiCol_ButtonActive] = Hex(0x646464);

	// Selectables, tree nodes, menu items
	c[ImGuiCol_Header] = Hex(0x37373D);
	c[ImGuiCol_HeaderHovered] = Hex(0x45454A);
	c[ImGuiCol_HeaderActive] = Hex(0x094771);

	// Scrollbars
	c[ImGuiCol_ScrollbarBg] = Hex(0x1E1E1E);
	c[ImGuiCol_ScrollbarGrab] = Hex(0x424245);
	c[ImGuiCol_ScrollbarGrabHovered] = Hex(0x686868);
	c[ImGuiCol_ScrollbarGrabActive] = Hex(0x9E9E9E);

	// Sliders, checkmarks
	c[ImGuiCol_SliderGrab] = Hex(0x686868);
	c[ImGuiCol_SliderGrabActive] = Hex(0x9E9E9E);
	c[ImGuiCol_CheckMark] = Hex(0xCCCCCC);

	// Separators and resize grips
	c[ImGuiCol_Separator] = Hex(0x3F3F46);
	c[ImGuiCol_SeparatorHovered] = Hex(0x686868);
	c[ImGuiCol_SeparatorActive] = Hex(0x007ACC);
	c[ImGuiCol_ResizeGrip] = Hex(0x424245, 0.5f);
	c[ImGuiCol_ResizeGripHovered] = Hex(0x686868);
	c[ImGuiCol_ResizeGripActive] = Hex(0x9E9E9E);

	// Tabs: inactive 2D2D2D, active matches editor background
	c[ImGuiCol_Tab] = Hex(0x2D2D2D);
	c[ImGuiCol_TabHovered] = Hex(0x3E3E42);
#if IMGUI_VERSION_NUM >= 19090
	c[ImGuiCol_TabSelected] = Hex(0x1E1E1E);
	c[ImGuiCol_TabSelectedOverline] = Hex(0x007ACC);
	c[ImGuiCol_TabDimmed] = Hex(0x2D2D2D);
	c[ImGuiCol_TabDimmedSelected] = Hex(0x252526);
#else
	c[ImGuiCol_TabActive] = Hex(0x1E1E1E);
	c[ImGuiCol_TabUnfocused] = Hex(0x2D2D2D);
	c[ImGuiCol_TabUnfocusedActive] = Hex(0x252526);
#endif

	// Tables
	c[ImGuiCol_TableHeaderBg] = Hex(0x252526);
	c[ImGuiCol_TableBorderStrong] = Hex(0x3F3F46);
	c[ImGuiCol_TableBorderLight] = Hex(0x2D2D30);
	c[ImGuiCol_TableRowBg] = Hex(0x000000, 0.0f);
	c[ImGuiCol_TableRowBgAlt] = Hex(0xFFFFFF, 0.03f);

	// Plots
	c[ImGuiCol_PlotLines] = Hex(0x9E9E9E);
	c[ImGuiCol_PlotLinesHovered] = Hex(0xF1F1F1);
	c[ImGuiCol_PlotHistogram] = Hex(0x007ACC);
	c[ImGuiCol_PlotHistogramHovered] = Hex(0x1C97EA);

	// Misc accents
	c[ImGuiCol_DragDropTarget] = Hex(0x007ACC);
	c[ImGuiCol_NavHighlight] = Hex(0x007ACC);
	c[ImGuiCol_NavWindowingHighlight] = Hex(0xFFFFFF, 0.70f);
	c[ImGuiCol_NavWindowingDimBg] = Hex(0x000000, 0.40f);
	c[ImGuiCol_ModalWindowDimBg] = Hex(0x000000, 0.50f);

	// Docking branch only
#ifdef IMGUI_HAS_DOCK
	c[ImGuiCol_DockingPreview] = Hex(0x007ACC, 0.60f);
	c[ImGuiCol_DockingEmptyBg] = Hex(0x1E1E1E);
#endif

	ImGui_ImplGlfw_InitForOpenGL(mWindow->GetNative(), true);
    bool imgui_init = ImGui_ImplOpenGL3_Init("#version 460");
    assert(imgui_init);
}
VoxfabDev::DevApp::~DevApp() {
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
}