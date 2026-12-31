#include "applicationclass.h"
#include "lb_math.h"

using namespace DirectX;

namespace
{
    float rot = 0.0f;
}

ApplicationClass::ApplicationClass()
    : m_direct3d(nullptr),
      m_cam(nullptr),
      m_model(nullptr),
      m_color_shader(nullptr),
      m_texture_shader(nullptr)
{
}

bool ApplicationClass::initialize(int screen_width, int screen_height, HWND hwnd)
{
    char texture_filename[128];
    bool result;

    m_direct3d = new D3DClass();
    result = m_direct3d->initialize(screen_width, screen_height, VSYNC_ENABLED, hwnd, FULL_SCREEN, SCREEN_DEPTH, SCREEN_NEAR);
    if (!result)
    {
        MessageBox(hwnd, "Could not initialize Direct3D.", "Error", MB_OK);
        return false;
    }

    // Create objects
    m_cam = new CameraClass();
    m_cam->set_position(0.0f, 0.0f, -5.0f);

    m_model = new ModelClass();

    // Set the name of the texture file that we will be loading
    strcpy_s(texture_filename, "../../../data/stone01.tga");
    
    result = m_model->initialize(m_direct3d->get_device(), m_direct3d->get_device_context(), texture_filename);
    if (!result)
    {
        MessageBox(hwnd, "Could not initialize model object.", "Error", MB_OK);
        return false;
    }

    // m_color_shader = new ColorShaderClass();
    // result = m_color_shader->initialize(m_direct3d->get_device(), hwnd);
    // if (!result)
    // {
    //     MessageBox(hwnd, "Could not initialize the color shader object.", "Error", MB_OK);
    //     return false;
    // }

    // Create and initialize the texture shader object
    m_texture_shader = new TextureShaderClass();

    result = m_texture_shader->initialize(m_direct3d->get_device(), hwnd);
    if (!result)
    {
        MessageBoxW(hwnd, L"Could not initialize the texture shader object.", L"Error", MB_OK);
        return false;
    }

    return true;
}

void ApplicationClass::shutdown()
{
    // Release objects
    if (m_color_shader)
    {
        m_color_shader->shutdown();
        delete m_color_shader;
        m_color_shader = nullptr;
    }

    if (m_model)
    {
        m_model->shutdown();
        delete m_model;
        m_model = nullptr;
    }

    if (m_cam)
    {
        delete m_cam;
        m_cam = nullptr;
    }

    if (m_direct3d)
    {
        m_direct3d->shutdown();
        delete m_direct3d;
        m_direct3d = nullptr;
    }
}

bool ApplicationClass::frame()
{
    bool result;

    // Update the scene
    update();
    
    // Render the scene
    result = render();
    if (!result)
    {
        return false;
    }

    return true;
}

void ApplicationClass::update()
{
    // Simple rotation test
    XMMATRIX mat_rot = XMMatrixRotationY(Math::sin(rot));
    mat_rot *= XMMatrixRotationZ(Math::sin(rot * 2.0f) * 0.2f);
    rot += 0.01f;
    m_direct3d->set_world_matrix(mat_rot);
}

bool ApplicationClass::render()
{
    XMMATRIX mat_world, mat_view, mat_proj;
    bool result;

    // Clear buffers
    m_direct3d->begin_scene(0.0f, 0.0f, 0.0f, 1.0f);

    // Generate the view matrix based on the camera's position
    m_cam->render();

    // Get copies of matrices
    m_direct3d->get_world_matrix(mat_world);
    m_cam->get_view_matrix(mat_view);
    m_direct3d->get_projection_matrix(mat_proj);

    // Put the model vertex and index buffers on the graphics pipeline to prepare them for drawing
    m_model->render(m_direct3d->get_device_context());

    // Render the model using the color shader
    result = m_color_shader->render(
        m_direct3d->get_device_context(),
        m_model->get_index_count(),
        mat_world, mat_view, mat_proj);
    if (!result)
    {
        return false;
    }

    // Present the rendered scene to the screen
    m_direct3d->end_scene();

    return true;
}
