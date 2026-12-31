#pragma once

#include <d3d11.h>
#include <d3dcompiler.h>
#include <DirectXMath.h>
#include <fstream>

class TextureShaderClass
{
private:
    struct MatrixBufferType
    {
        DirectX::XMMATRIX world;
        DirectX::XMMATRIX view;
        DirectX::XMMATRIX projection;
    };

public:
    TextureShaderClass();
    TextureShaderClass(const TextureShaderClass &);
    ~TextureShaderClass();

    bool initialize(ID3D11Device *, HWND);
    void shutdown();
    bool render(ID3D11DeviceContext *, int, DirectX::XMMATRIX, DirectX::XMMATRIX, DirectX::XMMATRIX, ID3D11ShaderResourceView *);

private:
    bool initialize_shader(ID3D11Device *, HWND, WCHAR *, WCHAR *);
    void shutdown_shader();
    
    // Write out errors to a text file if the HLSL shader couldn't be loaded
    void output_shader_error_message(ID3D10Blob *, HWND, WCHAR *);

    // Takes pointer to texture resource then assigns it to the shader using the new texture resource pointer
    bool set_shader_parameter(ID3D11DeviceContext *, DirectX::XMMATRIX, DirectX::XMMATRIX, DirectX::XMMATRIX, ID3D11ShaderResourceView *);
    // Renders the polygons
    void render_shader(ID3D11DeviceContext *, int);

    ID3D11VertexShader *m_vertex_shader;
    ID3D11PixelShader *m_pixel_shader;
    ID3D11InputLayout *m_layout;
    ID3D11Buffer *m_matrix_buffer;
    ID3D11SamplerState *m_sampler_state;
};