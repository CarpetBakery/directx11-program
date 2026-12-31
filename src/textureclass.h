#pragma once

#include <d3d11.h>
#include <cstdio>

class TextureClass
{
private:
    struct TargaHeader
    {
        unsigned char data1[12];
        unsigned short width;
        unsigned short height;
        unsigned char bpp;

        unsigned char data2;
    };

public:

    TextureClass();
    TextureClass(const TextureClass &);
    ~TextureClass();

    bool initialize(ID3D11Device *, ID3D11DeviceContext *, char *);
    void shutdown();

    ID3D11ShaderResourceView *get_texture();

    const int get_width() const;
    const int get_height() const;

private:
    // Load a targa image
    bool load_targa_32(char *);
    bool load_targa_32_resource(int res);

    // TODO: Support more image formats

    unsigned char *m_targa_data;
    ID3D11Texture2D *m_texture;
    ID3D11ShaderResourceView *m_texture_view;
    int m_width, m_height;
};