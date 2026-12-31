#include "textureshaderclass.h"

using namespace DirectX;

namespace
{
	const char vertex_src[] = R"(
		// -- Globals --
		cbuffer MatrixBuffer
		{
			matrix mat_world;
			matrix mat_view;
			matrix mat_proj;
		};

		// -- Typedefs --
		struct VertexInputType
		{
			float4 position : POSITION;
			float2 tex : TEXCOORD0;
		};

		struct PixelInputType
		{
			float4 position : SV_POSITION;
			float2 tex : TEXCOORD0;
			float fogFactor : FOG;
		};

		PixelInputType TextureVertexShader(VertexInputType input)
		{
			PixelInputType output;

			// For proper matrix math
			input.position.w = 1.0f;

			// World/view space
			float4 worldPosition = mul(input.position, mat_world);
			float4 viewPosition = mul(worldPosition, mat_view);

			// Clip/projection space
			output.position = mul(viewPosition, mat_proj);

			// Pass texture coords to fragment shader
			output.tex = input.tex;

			// -- Fog --
			float fogStart = 4.5f;
			float fogEnd = 6.0f;
			float dist = length(viewPosition.xyz);

			output.fogFactor = saturate((fogEnd - dist) / (fogEnd - fogStart));

			return output;
		}
	)";

	const char fragment_src[] = R"(
		// -- Globals --
		Texture2D shaderTexture : register(t0); // Texture resource
		SamplerState SampleType : register(s0); // Sounds like it has to do with mipmapping(?)

		// -- Typedefs --
		struct PixelInputType
		{
			float4 position : SV_POSITION;
			float2 tex : TEXCOORD0;
			float fogFactor : FOG;
		};

		float4 TexturePixelShader(PixelInputType input) : SV_TARGET
		{
			float4 textureColor;

			// Sample the pixel color from the texture using SamplerType at tex uv coords
			textureColor = shaderTexture.Sample(SampleType, input.tex);

			float4 fogColor = float4(0.0f, 0.0f, 0.0f, 1.0f);
			textureColor = lerp(fogColor, textureColor, input.fogFactor);
			
			return textureColor;
		}
	)";

}

TextureShaderClass::TextureShaderClass()
	: m_vertex_shader(nullptr),
	  m_pixel_shader(nullptr),
	  m_layout(nullptr),
	  m_matrix_buffer(nullptr),
	  m_sampler_state(nullptr)
{
}

TextureShaderClass::TextureShaderClass(const TextureShaderClass &other)
{
}

TextureShaderClass::~TextureShaderClass()
{
}

bool TextureShaderClass::initialize(ID3D11Device *device, HWND hwnd)
{
	bool result;
	wchar_t vs_filename[128];
	wchar_t ps_filename[128];
	int error;

	// Set the filename of the vertex shader
	error = wcscpy_s(vs_filename, 128, L"../../../data/texture.vs.hlsl");
	if (error != 0)
	{
		return false;
	}

	// Set the filename of the pixel shader
	error = wcscpy_s(ps_filename, 128, L"../../../data/texture.fs.hlsl");
	if (error != 0)
	{
		return false;
	}

	// Initialize vertex and pixel shaders
	result = initialize_shader(device, hwnd, vs_filename, ps_filename);
	if (!result)
	{
		return false;
	}

	return true;
}

void TextureShaderClass::shutdown()
{
	shutdown_shader();
}

bool TextureShaderClass::render(ID3D11DeviceContext *device_context, int index_count, XMMATRIX world_mat, XMMATRIX view_mat, XMMATRIX projection_mat, ID3D11ShaderResourceView *texture)
{
	bool result;

	// Set the shader parameters that it will use for rendering
	result = set_shader_parameter(device_context, world_mat, view_mat, projection_mat, texture);
	if (!result)
	{
		return false;
	}

	// Now, render the prepared buffers with the shader
	render_shader(device_context, index_count);

	return true;
}

bool TextureShaderClass::initialize_shader(ID3D11Device *device, HWND hwnd, WCHAR *vs_filename, WCHAR *ps_filename)
{
	HRESULT result;
	ID3D10Blob *error_message;
	ID3D10Blob *vertex_shader_buffer;
	ID3D10Blob *pixel_shader_buffer;
	D3D11_INPUT_ELEMENT_DESC polygon_layout[2];
	unsigned int num_elements;
	D3D11_BUFFER_DESC matrix_buffer_desc;
	D3D11_SAMPLER_DESC sampler_desc;

	// Initialize the pointers this function will use to null
	error_message = 0;
	vertex_shader_buffer = 0;
	pixel_shader_buffer = 0;

	// Compile the vertex shader code
	// result = D3DCompileFromFile(vs_filename, NULL, NULL, "TextureVertexShader", "vs_5_0", D3D10_SHADER_ENABLE_STRICTNESS, 0, &vertex_shader_buffer, &error_message);
	result = D3DCompile(vertex_src, sizeof(vertex_src)-1, "TextureShaderVertex", NULL, NULL, "TextureVertexShader", "vs_5_0", D3D10_SHADER_ENABLE_STRICTNESS, 0, &vertex_shader_buffer, &error_message);
	if (FAILED(result))
	{
		// If the shader failed to compile, it should've written something to the error message
		if (error_message)
		{
			output_shader_error_message(error_message, hwnd, vs_filename);
		}
		else
		{
			// If there was nothing in the error message, then it simply could not find the shader file itself
			MessageBoxW(hwnd, vs_filename, L"Missing Shader File", MB_OK);
		}
		return false;
	}

	// Compile the pixel shader code
	// result = D3DCompileFromFile(ps_filename, NULL, NULL, "TexturePixelShader", "ps_5_0", D3D10_SHADER_ENABLE_STRICTNESS, 0, &pixel_shader_buffer, &error_message);
	result = D3DCompile(fragment_src, sizeof(fragment_src)-1, "TextureShaderPixel", NULL, NULL, "TexturePixelShader", "ps_5_0", D3D10_SHADER_ENABLE_STRICTNESS, 0, &pixel_shader_buffer, &error_message);

	if (FAILED(result))
	{
		if (error_message)
		{
			output_shader_error_message(error_message, hwnd, ps_filename);
		}
		else
		{
			MessageBoxW(hwnd, ps_filename, L"Missing Shader File", MB_OK);
		}
		return false;
	}

	// Create the vertex shader from the buffer
	result = device->CreateVertexShader(vertex_shader_buffer->GetBufferPointer(), vertex_shader_buffer->GetBufferSize(), NULL, &m_vertex_shader);
	if (FAILED(result))
	{
		return false;
	}

	// Create the pixel shader from the buffer
	result = device->CreatePixelShader(pixel_shader_buffer->GetBufferPointer(), pixel_shader_buffer->GetBufferSize(), NULL, &m_pixel_shader);
	if (FAILED(result))
	{
		return false;
	}

	// Create the vertex input layout description.
	// This setup needs to match the VertexType struct in ModelClass and in the shader.
	polygon_layout[0].SemanticName = "POSITION";
	polygon_layout[0].SemanticIndex = 0;
	polygon_layout[0].Format = DXGI_FORMAT_R32G32B32_FLOAT;
	polygon_layout[0].InputSlot = 0;
	polygon_layout[0].AlignedByteOffset = 0;
	polygon_layout[0].InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
	polygon_layout[0].InstanceDataStepRate = 0;

	polygon_layout[1].SemanticName = "TEXCOORD";
	polygon_layout[1].SemanticIndex = 0;
	polygon_layout[1].Format = DXGI_FORMAT_R32G32_FLOAT;
	polygon_layout[1].InputSlot = 0;
	polygon_layout[1].AlignedByteOffset = D3D11_APPEND_ALIGNED_ELEMENT;
	polygon_layout[1].InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
	polygon_layout[1].InstanceDataStepRate = 0;

	// Get a count of the elements in the layout
	num_elements = sizeof(polygon_layout) / sizeof(polygon_layout[0]);

	// Create the vertex input layout
	result = device->CreateInputLayout(polygon_layout, num_elements, vertex_shader_buffer->GetBufferPointer(), vertex_shader_buffer->GetBufferSize(), &m_layout);
	if (FAILED(result))
	{
		return false;
	}

	// Release the vertex and pixel shader buffers since they are no longer needed
	vertex_shader_buffer->Release();
	vertex_shader_buffer = 0;

	pixel_shader_buffer->Release();
	pixel_shader_buffer = 0;

	// Setup the description of the dynamic matrix constant buffer that is in the vertex shader
	matrix_buffer_desc.Usage = D3D11_USAGE_DYNAMIC;
	matrix_buffer_desc.ByteWidth = sizeof(MatrixBufferType);
	matrix_buffer_desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	matrix_buffer_desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
	matrix_buffer_desc.MiscFlags = 0;
	matrix_buffer_desc.StructureByteStride = 0;

	// Create the constant buffer pointer so we can access the vertex shader constant buffer from within this class
	result = device->CreateBuffer(&matrix_buffer_desc, NULL, &m_matrix_buffer);
	if (FAILED(result))
	{
		return false;
	}

	// Create a texture sampler state description.
	sampler_desc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
	sampler_desc.AddressU = D3D11_TEXTURE_ADDRESS_WRAP;
	sampler_desc.AddressV = D3D11_TEXTURE_ADDRESS_WRAP;
	sampler_desc.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
	sampler_desc.MipLODBias = 0.0f;
	sampler_desc.MaxAnisotropy = 1;
	sampler_desc.ComparisonFunc = D3D11_COMPARISON_ALWAYS;
	sampler_desc.BorderColor[0] = 0;
	sampler_desc.BorderColor[1] = 0;
	sampler_desc.BorderColor[2] = 0;
	sampler_desc.BorderColor[3] = 0;
	sampler_desc.MinLOD = 0;
	sampler_desc.MaxLOD = D3D11_FLOAT32_MAX;

	// Create the texture sampler state
	result = device->CreateSamplerState(&sampler_desc, &m_sampler_state);
	if (FAILED(result))
	{
		return false;
	}

	return true;
}

void TextureShaderClass::shutdown_shader()
{
	if (m_sampler_state)
	{
		m_sampler_state->Release();
		m_sampler_state = nullptr;
	}

	if (m_matrix_buffer)
	{
		m_matrix_buffer->Release();
		m_matrix_buffer = nullptr;
	}

	if (m_layout)
	{
		m_layout->Release();
		m_layout = nullptr;
	}

	if (m_pixel_shader)
	{
		m_pixel_shader->Release();
		m_pixel_shader = nullptr;
	}

	if (m_vertex_shader)
	{
		m_vertex_shader->Release();
		m_vertex_shader = nullptr;
	}
}

void TextureShaderClass::output_shader_error_message(ID3D10Blob *error_message, HWND hwnd, WCHAR *shader_filename)
{
	char *compile_errors;
	unsigned long long buffersize, i;
	std::ofstream fout;

	// Get a pointer to the error message text buffer
	compile_errors = (char *)(error_message->GetBufferPointer());

	// Get the length of the message
	buffersize = error_message->GetBufferSize();

	// Open a file to write the error message to
	fout.open("shader_error.txt");

	// Write out the error message
	for (i = 0; i < buffersize; i++)
	{
		fout << compile_errors[i];
	}
	fout.close();

	error_message->Release();
	error_message = nullptr;

	MessageBoxW(hwnd, L"Error compiling shader. Check shader_error.txt for details.", shader_filename, MB_OK);
}

bool TextureShaderClass::set_shader_parameter(ID3D11DeviceContext *device_context, XMMATRIX world_mat, XMMATRIX view_mat, XMMATRIX projection_mat, ID3D11ShaderResourceView *texture)
{
	HRESULT result;
	D3D11_MAPPED_SUBRESOURCE mapped_resource;
	MatrixBufferType *data_ptr;
	unsigned int buffer_number;

	// Transpose the matrices to prepare them for the shader
	world_mat = XMMatrixTranspose(world_mat);
	view_mat = XMMatrixTranspose(view_mat);
	projection_mat = XMMatrixTranspose(projection_mat);

	// Lock the constant buffer so it can be written to
	result = device_context->Map(m_matrix_buffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped_resource);
	if (FAILED(result))
	{
		return false;
	}

	// Get a pointer to the data in the constant buffer
	data_ptr = (MatrixBufferType *)mapped_resource.pData;

	// Copy the matrices into the constant buffer
	data_ptr->world = world_mat;
	data_ptr->view = view_mat;
	data_ptr->projection = projection_mat;

	// Unlock constant buffer
	device_context->Unmap(m_matrix_buffer, 0);

	// Set the position of the constant buffer in the vertex shader
	buffer_number = 0;

	// Finally, set the constant buffer int he vertex shader with the updated values
	device_context->VSSetConstantBuffers(buffer_number, 1, &m_matrix_buffer);

	// Set shader texture resource in the pixel shader
	device_context->PSSetShaderResources(0, 1, &texture);

	return true;
}

void TextureShaderClass::render_shader(ID3D11DeviceContext *device_context, int index_count)
{
	// Set the vertex input layout
	device_context->IASetInputLayout(m_layout);

	// Set the vertex and pixel shaders that will be used to render
	device_context->VSSetShader(m_vertex_shader, NULL, 0);
	device_context->PSSetShader(m_pixel_shader, NULL, 0);

	// Set the sampler state in the pixel shader
	device_context->PSSetSamplers(0, 1, &m_sampler_state);

	// Render the mesh
	device_context->DrawIndexed(index_count, 0, 0);
}
