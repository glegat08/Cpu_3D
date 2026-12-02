#include "Engine.h"
#include "Math/Frustum.h"
#include "Resources/TextureLoader.h"
#include "DemoScenes/CubeScene.h"
#include "DemoScenes/FlowScene.h"
#include "DemoScenes/TerrainScene.h"
#include "DemoScenes/TriangleScene.h"
#include "DemoScenes/ParticleScene.h"
#include "DemoScenes/BlackHoleScene.h"
#include "DemoScenes/TextScene.h"
#include "Demo/TerrainDemo.h"
#include "DemoScenes/MWormholeScene.h"
#include "DemoScenes/GIFScene.h"
#include "DemoScenes/CurseScene.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <memory>
#include <thread>

namespace
{
    const uint32_t CLEAR_COLOR = Framebuffer::PackColor(20, 20, 40);
    constexpr SDL_Keycode SCENE_KEYS[] = { SDLK_1, SDLK_2, SDLK_3, SDLK_4, SDLK_5, SDLK_6, SDLK_7, SDLK_8 , SDLK_9 , SDLK_0 };

    // Uses one render thread per logical core, the main thread included.
    int RenderThreadCount()
    {
        return static_cast<int>(std::max(1u, std::thread::hardware_concurrency()));
    }

    // Returns the matrix that brings object-space normals to world space.
    glm::mat3 NormalMatrix(const glm::mat4& model)
    {
        return glm::transpose(glm::inverse(glm::mat3(model)));
    }

    // Tells whether an object-space box can be seen, testing it against the frustum planes of the object's model-view-projection.
    bool IsInsideFrustum(const BoundingBox& bounds, const glm::mat4& modelViewProjection)
    {
        return Frustum::FromMatrix(modelViewProjection).IsBoxInside(bounds);
    }
}

// Stores the settings and creates the framebuffer and renderer.
Engine::Engine(const ApplicationSettings& settings)
    : m_settings(settings)
    , m_framebuffer(settings.renderWidth, settings.renderHeight)
    , m_threadPool(RenderThreadCount())
    , m_tileRenderer(m_framebuffer, m_threadPool)
{
    m_light.direction = glm::vec3(-0.5f, -1.0f, -1.0f);
    m_light.color = glm::vec3(1.0f, 1.0f, 1.0f);
    m_projector.SetCullMode(TriangleProjector::CullMode::Back);
    const float aspect = static_cast<float>(m_framebuffer.GetWidth()) / m_framebuffer.GetHeight();
    m_camera.SetProjectionType(Camera::ProjectionType::Perspective);
    m_camera.SetPerspective(60.0f, aspect, 0.1f, 100.0f);
    m_camera.SetOrthographic(-2.0f * aspect, 2.0f * aspect, -2.0f, 2.0f, 0.1f, 100.0f);
    m_camera.SetPosition(glm::vec3(0.0f, 0.0f, 3.0f));
    m_camera.SetDirection(glm::vec3(0.0f, 0.0f, -1.0f));
    m_camera.SetUp(glm::vec3(0.0f, 1.0f, 0.0f));
}

// Releases SDL resources when the engine is destroyed.
Engine::~Engine()
{
    Shutdown();
}

BoundingBox Engine::CalculateMeshBounds(const std::vector<MeshTriangle>& triangles)
{
    BoundingBox bounds = BoundingBox::Empty();

    for (const MeshTriangle& triangle : triangles)
    {
        bounds.Expand(triangle.v0.position);
        bounds.Expand(triangle.v1.position);
        bounds.Expand(triangle.v2.position);
    }

    return bounds;
}

// Starts SDL, opens the window and sets up the display.
bool Engine::Initialize()
{
    if (!SDL_Init(SDL_INIT_VIDEO))
    {
        SDL_Log("SDL_Init: %s", SDL_GetError());
        return false;
    }

    m_window = SDL_CreateWindow(m_settings.windowTitle.c_str(), m_settings.windowWidth, m_settings.windowHeight, 0);
    if (!m_window)
    {
        SDL_Log("SDL_CreateWindow: %s", SDL_GetError());
        SDL_Quit();
        return false;
    }

    if (!m_display.Init(m_window, m_framebuffer.GetWidth(), m_framebuffer.GetHeight()))
    {
        Shutdown();
        return false;
    }

    if (!MeshLoader::LoadObj("Assets/noe_renegade/noe_renegade.obj", m_noeTriangles))
        SDL_Log("Failed to load noe_renegade.obj");

	if (!MeshLoader::LoadObj("Assets/cube.obj", m_cubeTriangles))
		SDL_Log("Failed to load cube.obj");

    m_cubeBounds = CalculateMeshBounds(m_cubeTriangles);
    m_noeBounds = CalculateMeshBounds(m_noeTriangles);
    
    if (!TextureLoader::Load("Assets/texture1.bmp", m_texture1))
        SDL_Log("Failed to load texture");

    if (!TextureLoader::Load("Assets/texture2.bmp", m_texture2))
        SDL_Log("Failed to load texture");

    if (!TextureLoader::Load("Assets/texture3.bmp", m_texture3))
        SDL_Log("Failed to load texture");

	if (!TextureLoader::Load("Assets/noe_renegade/texture4.bmp", m_texture4))
		SDL_Log("Failed to load texture");

    if (!m_audioManager.Initialize() || !m_audioManager.LoadMusic("Assets/piano.wav") || !m_audioManager.PlayMusic())
        SDL_Log("Music disabled, the demo continues without sound.");

	m_sceneManager.AddScene(std::make_unique<TextScene>());
    m_sceneManager.AddScene(std::make_unique<CubeScene>());
    m_sceneManager.AddScene(std::make_unique<TriangleScene>());
    m_sceneManager.AddScene(std::make_unique<MWormholeScene>());
    m_sceneManager.AddScene(std::make_unique<TerrainScene>());
    m_sceneManager.AddScene(std::make_unique<FlowScene>(m_threadPool));
    m_sceneManager.AddScene(std::make_unique<ParticleScene>());
	m_sceneManager.AddScene(std::make_unique<BlackHoleScene>());
    m_sceneManager.AddScene(std::make_unique<GIFScene>());
	m_sceneManager.AddScene(std::make_unique<CurseScene>());
    //m_sceneManager.SetScene(0, *this);

    //Demo sequence


    //I WANT AN INTRO SCENE DURING 10-15s
	m_demoTimeline.AddScene(0, 27.0f); //INTRO SCENE                                                     FINISHED
    //THE MUSIC IS 2min50s
	m_demoTimeline.AddScene(1, 20.0f); //CUBE AND MESH NEED TRANSFORMATION                               FINISHED
    m_demoTimeline.AddScene(2, 3.0f);  //TEXTURING NEED A DEMO                                           NOT F
    m_demoTimeline.AddScene(3, 30.0f); //WORMHOLE                                                        FINISHED
	m_demoTimeline.AddScene(4, static_cast<float>(TerrainDemo::StepCount * TerrainDemo::StepSeconds)); //FINISHED
    m_demoTimeline.AddScene(5, 10.0f); //FLOW                                                            FINISHED
	m_demoTimeline.AddScene(6, 15.0f); //PARTICLE SCENE                                                  FINISHED
	m_demoTimeline.AddScene(7, 30.0f); //BLACK HOLE                                                      FINISHED
	m_demoTimeline.AddScene(8, 15.0f); //GIF SCENE                                                       FINISHED
	m_demoTimeline.AddScene(9, 15.0f); //CURSE SCENE                                                     FINISHED

    //Start the demo
    m_demoTimeline.Start(*this, m_sceneManager);

    m_running = true;
    return true;
}
 
// Initializes the camera with perspective projection.
void Engine::InitCameraPerspective()
{
	m_camera.SetProjectionType(Camera::ProjectionType::Perspective);
	m_camera.SetPerspective(60.0f, static_cast<float>(m_framebuffer.GetWidth()) / m_framebuffer.GetHeight(), 0.1f, 100.0f);
	m_camera.SetPosition(glm::vec3(0.0f, 0.0f, 5.0f));
	m_camera.SetDirection(glm::vec3(0.0f, 0.0f, -1.0f));
	m_camera.SetUp(glm::vec3(0.0f, 1.0f, 0.0f));
}

// Initializes the camera with orthographic projection.
void Engine::InitCameraOrthographic()
{
	m_camera.SetProjectionType(Camera::ProjectionType::Orthographic);
	m_camera.SetOrthographic(-2.0f, 2.0f, -1.5f, 1.5f, 0.1f, 100.0f);
	m_camera.SetPosition(glm::vec3(0.0f, 0.0f, 5.0f));
	m_camera.SetDirection(glm::vec3(0.0f, 0.0f, -1.0f));
	m_camera.SetUp(glm::vec3(0.0f, 1.0f, 0.0f));
}

// Runs the main loop until the user quits.
void Engine::Run()
{
    auto previousTime = std::chrono::steady_clock::now();

    float demoElapsed = 0.0f;

    const float demoDuration =
        27.0f +
        20.0f +
        3.0f +
        30.0f +
        static_cast<float>(TerrainDemo::StepCount * TerrainDemo::StepSeconds) +
        10.0f +
        15.0f +
        30.0f +
        15.0f +
        15.0f;


    while (m_running)
    {
        const auto currentTime = std::chrono::steady_clock::now();
        const double elapsed = std::chrono::duration<double>(currentTime - previousTime).count();
        const float deltaTime = static_cast<float>(glm::min(elapsed, 0.1));
        previousTime = currentTime;
        ProcessEvents();

        if (!m_running)
            break;

        UpdateCamera(deltaTime);
        m_demoTimeline.Update(*this, m_sceneManager, deltaTime);
        m_sceneManager.Update(*this, deltaTime);

        if (m_demoAutoQuit)
            demoElapsed += deltaTime;

        if (!m_introMusicFinished && m_audioManager.GetPlaybackTime() >= 26000.0)
        {
            m_introMusicFinished = true;

            if (m_audioManager.LoadMusic("Assets/techno3.wav") && m_audioManager.PlayMusic())
                SDL_Log("Intro finished. Techno music started.");
            else
                SDL_Log("Failed to start techno music.");
        }

        Render();
        if (m_fpsCounter.Tick())
        {
            UpdateFpsDisplay();
        }

        if (m_demoAutoQuit && demoElapsed >= demoDuration)
        {
            SDL_Log("Demo finished. Closing application.");
            m_running = false;
        }
    }
}

// Releases the display, the window and SDL.
void Engine::Shutdown()
{
    m_sceneManager.Shutdown(*this);

    if (m_window)
    {
        SetMouseLook(false);
    }

    m_display.Shutdown();
    m_audioManager.Shutdown();

    if (m_window)
    {
        SDL_DestroyWindow(m_window);
        m_window = nullptr;
        SDL_Quit();
    }

    m_running = false;
}

// Handles window events and stops on close or Escape.
void Engine::ProcessEvents()
{
    SDL_Event event;
    while (SDL_PollEvent(&event))
    {
        if (event.type == SDL_EVENT_QUIT)
        {
            m_running = false;
        }

        else if (event.type == SDL_EVENT_WINDOW_FOCUS_LOST)
        {
            SetMouseLook(false);
        }

        else if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN && event.button.button == SDL_BUTTON_RIGHT && m_sceneCameraEnabled)
        {
            SetMouseLook(true);
        }

        else if (event.type == SDL_EVENT_MOUSE_BUTTON_UP && event.button.button == SDL_BUTTON_RIGHT && m_sceneCameraEnabled)
        {
            SetMouseLook(false);
        }

        else if (event.type == SDL_EVENT_MOUSE_MOTION && m_mouseLook)
        {
            m_cameraController.Rotate(m_camera, glm::vec2(event.motion.xrel, event.motion.yrel));
        }

        else if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat)
        {
            const SDL_Keycode key = event.key.key;
            const auto sceneKey = std::find(std::begin(SCENE_KEYS), std::end(SCENE_KEYS), key);

            if (key == SDLK_ESCAPE)
                m_running = false;
            else if (sceneKey != std::end(SCENE_KEYS))
            {
                m_demoTimeline.Stop();
                m_sceneManager.SetScene(static_cast<std::size_t>(sceneKey - std::begin(SCENE_KEYS)), *this);
            }

            if (event.key.key == SDLK_O)
                m_camera.SetProjectionType(Camera::ProjectionType::Orthographic);
            else if (key == SDLK_P)
                m_camera.SetProjectionType(Camera::ProjectionType::Perspective);
            else if (key == SDLK_F3)
                m_stats.Log();
            else
                m_sceneManager.OnKeyDown(*this, key);

            UpdateFpsDisplay();
        }
    }
}

// Captures or releases the mouse for camera rotation.
void Engine::SetMouseLook(bool enabled)
{
    if (enabled == m_mouseLook)
    {
        return;
    }

    if (SDL_SetWindowRelativeMouseMode(m_window, enabled))
    {
        m_mouseLook = enabled;
    }
}

// Reads continuous keyboard input and updates camera movement.
void Engine::UpdateCamera(float deltaTime)
{
    if (!m_sceneCameraEnabled || SDL_GetKeyboardFocus() != m_window)
    {
        return;
    }

    const bool* keys = SDL_GetKeyboardState(nullptr);
    // Resolve ZQSD using the active keyboard layout rather than physical positions.
    const auto isPressed = [keys](SDL_Keycode key)
    {
        const SDL_Scancode scancode = SDL_GetScancodeFromKey(key, nullptr);
        return scancode != SDL_SCANCODE_UNKNOWN && keys[scancode];
    };
    const glm::vec3 input(
        static_cast<float>(isPressed(SDLK_D)) - isPressed(SDLK_Q),
        static_cast<float>(keys[SDL_SCANCODE_SPACE]) - (keys[SDL_SCANCODE_LCTRL] || keys[SDL_SCANCODE_RCTRL]),
        static_cast<float>(isPressed(SDLK_Z)) - isPressed(SDLK_S));

    m_cameraController.Move(m_camera, input, deltaTime, keys[SDL_SCANCODE_LSHIFT] || keys[SDL_SCANCODE_RSHIFT]);
}

// Shows the FPS, CPU render time, thread count, triangle and pixel counts in the window title.
void Engine::UpdateFpsDisplay()
{
    const ThreadStats total = m_stats.Total();

    char title[256];
    std::snprintf(title, sizeof(title),
        "%s | %.0f FPS | CPU render %.3f ms | %d threads | objects culled %d | triangles %d processed, %d rasterized | pixels %lld processed, %lld drawn",
        (m_sceneStatus.empty() ? m_settings.windowTitle.c_str() : m_sceneStatus.c_str()), m_fpsCounter.GetFps(), m_fpsCounter.GetRenderTimeMs(),
        static_cast<int>(m_stats.threads.size()), m_stats.culledObjects, m_stats.submittedTriangles, m_stats.rasterizedTriangles,
        static_cast<long long>(total.coveredPixels), static_cast<long long>(total.shadedPixels));

    SDL_SetWindowTitle(m_window, title);
}

// Returns the camera projection matrix multiplied by its view matrix.
glm::mat4 Engine::ViewProjection() const
{
    return m_camera.GetProjectionMatrix() * m_camera.GetViewMatrix();
}

// Draws the loaded mesh with a model matrix, unless its bounding box is entirely outside the camera frustum.
void Engine::DrawMesh(const std::vector<MeshTriangle>& triangles, const BoundingBox& bounds, const glm::vec3& color, const glm::mat4& model, const glm::mat4& viewProjection, const PixelShader& shader)
{
    const glm::mat4 modelViewProjection = viewProjection * model;
    if (!IsInsideFrustum(bounds, modelViewProjection))
    {
        ++m_stats.culledObjects;
        return;
    }

    const glm::mat3 normalMatrix = NormalMatrix(model);
    for (const MeshTriangle& tri : triangles)
    {
        DrawWorldTriangle({ tri.v0.position, { color, tri.v0.uv, tri.v0.normal } },
            { tri.v1.position, { color, tri.v1.uv, tri.v1.normal } },
            { tri.v2.position, { color, tri.v2.uv, tri.v2.normal } },
            modelViewProjection, normalMatrix, shader);
    }
}

// Brings normals to world space, clips and projects a triangle with its object's model-view-projection, then queues the resulting triangles.
void Engine::DrawWorldTriangle(ModelVertex v0, ModelVertex v1, ModelVertex v2,
    const glm::mat4& modelViewProjection, const glm::mat3& normalMatrix, const PixelShader& shader)
{
    v0.varyings.normal = normalMatrix * v0.varyings.normal;
    v1.varyings.normal = normalMatrix * v1.varyings.normal;
    v2.varyings.normal = normalMatrix * v2.varyings.normal;
    ++m_stats.submittedTriangles;

    const int count = m_projector.Project(v0, v1, v2, modelViewProjection,
        m_framebuffer.GetWidth(), m_framebuffer.GetHeight(), m_projectedTriangles);

    for (int i = 0; i < count; ++i)
    {
        const TriangleProjector::Triangle& triangle = m_projectedTriangles[i];
        m_tileRenderer.Submit(triangle[0], triangle[1], triangle[2], shader);
    }
}

// Starts a frame of the tile renderer, cleared to the background color.
void Engine::BeginTileFrame()
{
    m_tileRenderer.BeginFrame(CLEAR_COLOR);
}

// Draws the queued triangles on all threads and records the frame counters.
void Engine::EndTileFrame()
{
    m_tileRenderer.EndFrame();
    m_stats.Collect(m_tileRenderer.GetThreadStats(), m_tileRenderer.GetRasterizedTriangleCount());
}

// Draws the active scene, measures its CPU time and presents the frame.
void Engine::Render()
{
    const auto renderStart = std::chrono::steady_clock::now();
    m_stats.Reset();

    m_sceneManager.Render(*this);

    const auto renderEnd = std::chrono::steady_clock::now();
    m_stats.frameMs = std::chrono::duration<float, std::milli>(renderEnd - renderStart).count();
    m_fpsCounter.AddRenderTime(m_stats.frameMs);
    m_display.Present(m_framebuffer);
}