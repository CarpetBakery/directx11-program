#include "textureclass.h"

#include "content.h"

#include <chrono>

namespace
{
	constexpr int BYTES_PER_PIXEL_32 = 4;
}

TextureClass::TextureClass()
	: m_targa_data(nullptr),
	  m_texture(nullptr),
	  m_texture_view(nullptr)
{
}

TextureClass::TextureClass(const TextureClass &other)
{
}

TextureClass::~TextureClass()
{
}

bool TextureClass::initialize(ID3D11Device *device, ID3D11DeviceContext *device_context, char *filename)
{
	bool result;
	int height, width;
	D3D11_TEXTURE2D_DESC texture_desc;
	HRESULT hresult;
	unsigned int row_pitch;
	D3D11_SHADER_RESOURCE_VIEW_DESC srv_desc;

	// Load image into memory
	// result = load_targa_32(filename);
	result = load_targa_32_resource(IDR_STONE);
	if (!result)
	{
		return false;
	}

	// Setup description of DirectX texture
	texture_desc.Height = m_height;
	texture_desc.Width = m_width;
	texture_desc.MipLevels = 0;
	texture_desc.ArraySize = 1;
	texture_desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	texture_desc.SampleDesc.Count = 1;
	texture_desc.SampleDesc.Quality = 0;
	texture_desc.Usage = D3D11_USAGE_DEFAULT;
	texture_desc.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;
	texture_desc.CPUAccessFlags = 0;
	texture_desc.MiscFlags = D3D11_RESOURCE_MISC_GENERATE_MIPS;

	// Create empty texture
	hresult = device->CreateTexture2D(&texture_desc, NULL, &m_texture);
	if (FAILED(hresult))
	{
		return false;
	}

	// Set the row pitch of the image data
	row_pitch = (m_width * 4) * sizeof(unsigned char);

	// Copy image data into the texture.
	// NOTE: use Map/Unmap for data that is going to be reloaded frequently. We use UpdateSubresource for data
	// that only needs to be uploaded once.
	device_context->UpdateSubresource(m_texture, 0, NULL, m_targa_data, row_pitch, 0);

	// Setup shader resource view description
	srv_desc.Format = texture_desc.Format;
	srv_desc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
	srv_desc.Texture2D.MostDetailedMip = 0;
	srv_desc.Texture2D.MipLevels = -1;

	// Create the shader resource view for the texture
	hresult = device->CreateShaderResourceView(m_texture, &srv_desc, &m_texture_view);
	if (FAILED(hresult))
	{
		return false;
	}

	// Generate mipmaps
	device_context->GenerateMips(m_texture_view);

	// Release image data
	delete[] m_targa_data;
	m_targa_data = nullptr;

	return true;
}

void TextureClass::shutdown()
{
	if (m_texture_view)
	{
		m_texture_view->Release();
		m_texture_view = nullptr;
	}

	if (m_texture)
	{
		m_texture->Release();
		m_texture = nullptr;
	}

	if (m_targa_data)
	{
		delete[] m_targa_data;
		m_targa_data = nullptr;
	}
}

bool TextureClass::load_targa_32(char *filename)
{
	// printf("Loading %s\n", filename);
	// auto before = std::chrono::high_resolution_clock::now();

	// NOTE: Targa images are stored upside-down, and need to be flipped before usage.
	int error, bpp, image_size, index, i, j, k;
	FILE *file;
	unsigned int count;
	TargaHeader file_header;
	unsigned char *image;

	// Open targa file for reading in binary
	error = fopen_s(&file, filename, "rb");
	if (error != 0)
	{
		return false;
	}

	// Read header
	count = (unsigned int)fread(&file_header, sizeof(TargaHeader), 1, file);
	if (count != 1)
	{
		return false;
	}

	// Get important information from header
	m_width = (int)file_header.width;
	m_height = (int)file_header.height;
	bpp = (int)file_header.bpp;

	// We only support 32-bit images
	if (bpp != 32)
	{
		return false;
	}

	// Calculate the size of the 32-bit image data & allocate memory
	image_size = m_width * m_height * BYTES_PER_PIXEL_32;
	image = new unsigned char[image_size];

	// Read in the targa image data
	count = (unsigned int)fread(image, 1, image_size, file);
	if (count != image_size)
	{
		return false;
	}

	// Close file
	error = fclose(file);
	if (error != 0)
	{
		return false;
	}

	// Allocate memory for targa destination data
	m_targa_data = new unsigned char[image_size];

	index = 0;
	k = (m_width * m_height * 4) - (m_width * 4);

	// Now copy the targa image data into the targa destination array in the correct order since the targa format is stored upside down and also is not in RGBA order.
	for (j = 0; j < m_height; j++)
	{
		for (i = 0; i < m_width; i++)
		{
			m_targa_data[index + 0] = image[k + 2]; // Red.
			m_targa_data[index + 1] = image[k + 1]; // Green.
			m_targa_data[index + 2] = image[k + 0]; // Blue
			m_targa_data[index + 3] = image[k + 3]; // Alpha

			// Increment the indexes into the targa data.
			k += 4;
			index += 4;
		}

		// Set the targa image data index back to the preceding row at the beginning of the column since its reading it in upside down.
		k -= (m_width * 8);
	}

	// Release the targa image data now that it was copied into the destination array.
	delete[] image;
	image = nullptr;

	// std::chrono::duration<float, std::milli> duration = std::chrono::high_resolution_clock::now() - before;
	// printf("Finished loading %s, took %f ms", filename, duration.count());

	return true;
}

bool TextureClass::load_targa_32_resource(int res)
{
	if (m_targa_data)
	{
		// Don't try to load the data twice
		return true;
	}
	
	int bpp, image_size, index, i, j, k;
	TargaHeader file_header{};
	const unsigned char *image;

	// Read resource
	const void *res_data = nullptr;
	unsigned long res_size = 0;
	if (!Content::load_resource(res, &res_data, &res_size))
	{
		return false;
	}

	unsigned char *ptr = (unsigned char *)res_data;

	// Read header
	if (res_size < sizeof(TargaHeader))
	{
		return false;
	}
	memcpy(&file_header, ptr, sizeof(TargaHeader));
	ptr += sizeof(TargaHeader);

	// Get important information from header
	m_width = (int)file_header.width;
	m_height = (int)file_header.height;
	bpp = (int)file_header.bpp;

	// We only support 32-bit images
	if (bpp != 32)
	{
		return false;
	}
	
	// Calculate the size of the 32-bit image data & allocate memory
	image_size = m_width * m_height * BYTES_PER_PIXEL_32;
	if (res_size < sizeof(TargaHeader) + image_size)
	{
		return false;
	}
	image = ptr;

	// Allocate memory for targa destination data
	m_targa_data = new unsigned char[image_size];

	index = 0;
	k = (m_width * m_height * 4) - (m_width * 4);

	// Now copy the targa image data into the targa destination array in the correct order since the targa format is stored upside down and also is not in RGBA order.
	for (j = 0; j < m_height; j++)
	{
		for (i = 0; i < m_width; i++)
		{
			m_targa_data[index + 0] = image[k + 2]; // Red.
			m_targa_data[index + 1] = image[k + 1]; // Green.
			m_targa_data[index + 2] = image[k + 0]; // Blue
			m_targa_data[index + 3] = image[k + 3]; // Alpha

			// Increment the indexes into the targa data.
			k += 4;
			index += 4;
		}

		// Set the targa image data index back to the preceding row at the beginning of the column since its reading it in upside down.
		k -= (m_width * 8);
	}

	return true;
}

ID3D11ShaderResourceView *TextureClass::get_texture()
{
	return m_texture_view;
}

const int TextureClass::get_width() const
{
	return m_width;
}

const int TextureClass::get_height() const
{
	return m_height;
}