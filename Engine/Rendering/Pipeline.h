#pragma once
#include "Scene/Scene.h"
#include "Scene/Camera.h"
#include "Framebuffer.h"
#include "RenderPass.h"

class Pipeline
{
public:
    Pipeline() = default;
    virtual ~Pipeline() = default;

    // Prepares the pipeline before the first frame.
    virtual void Initialize() = 0;

    //CPU based rendering, this function will be called for each frame to render the scene
    virtual void Execute(Scene& scene, Camera& camera, Framebuffer& framebuffer) = 0;

private:
};
