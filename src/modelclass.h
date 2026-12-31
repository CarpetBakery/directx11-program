#pragma once

#include <d3d11.h>
#include <DirectXMath.h>

#include "textureclass.h"

class ModelClass
{
private:
    struct VertexType
    {
        DirectX::XMFLOAT3 position;
        // DirectX::XMFLOAT4 color;
        DirectX::XMFLOAT2 texture;
    };

    ID3D11Buffer *m_vertex_buffer;
    ID3D11Buffer *m_index_buffer;
    int m_vertex_count;
    int m_index_count;

    TextureClass *m_texture;

    bool initialize_buffers(ID3D11Device *);
    void shutdown_buffers();
    void render_buffers(ID3D11DeviceContext *);

    bool load_texture(ID3D11Device *, ID3D11DeviceContext *, char *);
    void release_texture();

public:
    ModelClass();
    ModelClass(const ModelClass &) = default;
    ~ModelClass() = default;

    bool initialize(ID3D11Device *, ID3D11DeviceContext *, char *);
    void shutdown();
    void render(ID3D11DeviceContext *);

    int get_index_count();
    ID3D11ShaderResourceView *get_texture();
};