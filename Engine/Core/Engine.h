#pragma once

#include "ApplicationSettings.h"
#include "FpsCounter.h"
#include "Stats.h"
#include "Audio/AudioManager.h"
#include "Math/BoundingBox.h"
#include "Rendering/Display.h"
#include "Rendering/Framebuffer.h"
#include "Rendering/ThreadPool.h"
#include "Rendering/TileRenderer.h"
#include "Rendering/TriangleProjector.h"
#include "Resources/MeshLoader.h"
#include "Resources/Texture.h"
#include "Scene/Camera.h"
#include "Scene/CameraController.h"
#include "Scene/Light.h"
#include "Scene/SceneManager.h"
#include "Demo/DemoTimeline.h"

struct SDL_Window;

class Engine
{
public:
	friend class CubeScene;
	friend class TriangleScene;
	friend class TerrainScene;
	friend class FlowScene;
	friend class ParticleScene;
	friend class BlackHoleScene;
	friend class TextScene;
	friend class MWormholeScene;
	friend class GIFScene;
	friend class CurseScene;

    explicit Engine(const ApplicationSettings& settings);

    // Releases SDL resources when the engine is destroyed.
    ~Engine();

    // Starts SDL, opens the window and sets up the display.
    bool Initialize();

    // Runs the main loop until the user quits.
    void Run();

    // Releases the display, the window and SDL.
    void Shutdown();

private:
    static constexpr float AMBIENT = 0.15f;

    // Handles window events and stops on close or Escape.
    void ProcessEvents();

    // Reads continuous keyboard input and updates camera movement.
    void UpdateCamera(float deltaTime);

    // Captures or releases the mouse for camera rotation.
    void SetMouseLook(bool enabled);

    // Draws the active scene, measures its CPU time and presents the frame.
    void Render();
    // Starts a frame of the tile renderer, cleared to the background color.
    void BeginTileFrame();

    // Draws the queued triangles on all threads and records the frame counters.
    void EndTileFrame();

    // Returns the camera projection matrix multiplied by its view matrix.
    glm::mat4 ViewProjection() const;

    // Draws the loaded mesh with a model matrix, unless its bounding box is entirely outside the camera frustum.
    void DrawMesh(const std::vector<MeshTriangle>& triangles, const BoundingBox& bounds, const glm::vec3& color, const glm::mat4& model, const glm::mat4& viewProjection, const PixelShader& shader);

    // Brings normals to world space, clips and projects a triangle with its object's model-view-projection, then queues the resulting triangles.
    void DrawWorldTriangle(ModelVertex v0, ModelVertex v1, ModelVertex v2,
        const glm::mat4& modelViewProjection, const glm::mat3& normalMatrix, const PixelShader& shader);

    // Shows the FPS, CPU render time, thread count, triangle and pixel counts in the window title.
    void UpdateFpsDisplay();

	// Initializes the camera with perspective projection.
	void InitCameraPerspective();

	// Initializes the camera with orthographic projection.
	void InitCameraOrthographic();

    BoundingBox CalculateMeshBounds(const std::vector<MeshTriangle>& triangles);

    ApplicationSettings m_settings;
    SDL_Window* m_window = nullptr;
    Framebuffer m_framebuffer;
    ThreadPool m_threadPool;
    TileRenderer m_tileRenderer;
    TriangleProjector m_projector;
    TriangleProjector::Triangles m_projectedTriangles;
    Camera m_camera;
    Light m_light;
    CameraController m_cameraController;
    Display m_display;
    FpsCounter m_fpsCounter;
    Stats m_stats;
    SceneManager m_sceneManager;
    AudioManager m_audioManager;
    DemoTimeline m_demoTimeline;

    std::vector<MeshTriangle> m_cubeTriangles;
    std::vector<MeshTriangle> m_noeTriangles;
    std::vector<MeshTriangle> m_justATextureTriangles;

    BoundingBox m_cubeBounds = BoundingBox::Empty();
    BoundingBox m_noeBounds = BoundingBox::Empty();
    BoundingBox m_justATextureBounds = BoundingBox::Empty();

	Texture m_texture1;
	Texture m_texture2;
	Texture m_texture3;
	Texture m_texture4;

    bool m_running = false;
    bool m_mouseLook = false;
    bool m_sceneCameraEnabled = true;
    bool m_introMusicFinished = false;
	bool m_demoAutoQuit = true;
    std::string m_sceneStatus;
};