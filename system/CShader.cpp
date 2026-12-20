#include	"CShader.h"
#include	"dx11helper.h"
#include	"renderer.h"

void CShader::Create(std::string vs, std::string ps, std::string gs)
{

	// 頂点データの定義
//	D3D11_INPUT_ELEMENT_DESC layout[] =
//	{
//		{ "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT,		0,	D3D11_APPEND_ALIGNED_ELEMENT,	D3D11_INPUT_PER_VERTEX_DATA, 0 },
//		{ "NORMAL",   0, DXGI_FORMAT_R32G32B32_FLOAT,		0,	D3D11_APPEND_ALIGNED_ELEMENT,	D3D11_INPUT_PER_VERTEX_DATA, 0 },
//		{ "COLOR",    0, DXGI_FORMAT_R32G32B32A32_FLOAT,	0,	D3D11_APPEND_ALIGNED_ELEMENT,	D3D11_INPUT_PER_VERTEX_DATA, 0 },
//		{ "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT,			0,	D3D11_APPEND_ALIGNED_ELEMENT,   D3D11_INPUT_PER_VERTEX_DATA, 0 }
//	};

	// ワンスキン対応　
	D3D11_INPUT_ELEMENT_DESC layout[] =
	{
		{ "POSITION",	0, DXGI_FORMAT_R32G32B32_FLOAT,		0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{ "NORMAL",		0, DXGI_FORMAT_R32G32B32_FLOAT,		0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{ "COLOR",		0, DXGI_FORMAT_R32G32B32A32_FLOAT,	0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{ "TEXCOORD",	0, DXGI_FORMAT_R32G32_FLOAT,		0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{ "BONEINDEX",	0, DXGI_FORMAT_R32G32B32A32_SINT,	0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{ "BONEWEIGHT",	0, DXGI_FORMAT_R32G32B32A32_FLOAT,	0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0 }
	};

	unsigned int numElements = ARRAYSIZE(layout);

	ID3D11Device* device;
	device = Renderer::GetDevice();

	// 頂点シェーダーオブジェクトを生成、同時に頂点レイアウトも生成
	bool sts = CreateVertexShader(device,
			vs.c_str(),
			"main",
			"vs_5_0",
			layout,
			numElements,
			&m_pVertexShader,
			&m_pVertexLayout);
	if (!sts) {
		MessageBoxA(nullptr, "CreateVertexShader error", "error", MB_OK);
		return;
	}

	// ピクセルシェーダーを生成
	sts = CreatePixelShader(			// ピクセルシェーダーオブジェクトを生成
		device,							// デバイスオブジェクト
		ps.c_str(),
		"main",
		"ps_5_0",
		&m_pPixelShader);
	if (!sts) {
		MessageBoxA(nullptr, "CreatePixelShader error", "error", MB_OK);
		return;
	}

	if (gs != "") {
		// ピクセルシェーダーを生成
		sts = CreateGeometryShader(			// ピクセルシェーダーオブジェクトを生成
			device,							// デバイスオブジェクト
			gs.c_str(),
			"main",
			"gs_5_0",
			&m_pGeometryShader);
		if (!sts) {
			MessageBoxA(nullptr, "CreateGeometryShader error", "error", MB_OK);
			return;
		}
	}

	// ボーン行列用定数バッファを作成
	D3D11_BUFFER_DESC bd{};
	bd.Usage = D3D11_USAGE_DEFAULT;
	bd.ByteWidth = sizeof(Matrix4x4) * 400;
	bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	bd.CPUAccessFlags = 0;

	HRESULT hr = device->CreateBuffer(
		&bd,
		nullptr,
		m_pBoneMatrixBuffer.GetAddressOf()
	);

	if (FAILED(hr))
	{
		MessageBoxA(nullptr, "BoneMatrixBuffer Create error", "error", MB_OK);
		return;
	}






	return;
}

void CShader::SetGPU() {

	ID3D11DeviceContext* devicecontext;

	devicecontext = Renderer::GetDeviceContext();

	devicecontext->VSSetShader(m_pVertexShader.Get(), nullptr, 0);		// 頂点シェーダーをセット
	devicecontext->PSSetShader(m_pPixelShader.Get(), nullptr, 0);		// ピクセルシェーダーをセット
	devicecontext->GSSetShader(m_pGeometryShader.Get(), nullptr, 0);	// ジオメトリシェーダーをセット
	devicecontext->IASetInputLayout(m_pVertexLayout.Get());				// 頂点レイアウトセット
}

void CShader::SetBoneMatrix(const Matrix4x4* matrices, unsigned int count)
{
	if (!m_pBoneMatrixBuffer || matrices == nullptr || count == 0)
		return;

	if (count > 400)
		count = 400;

	Matrix4x4 boneMatrices[400]{};

	for (unsigned int i = 0; i < count; i++)
	{
		boneMatrices[i] = matrices[i];
	}

	Renderer::GetDeviceContext()->UpdateSubresource(
		m_pBoneMatrixBuffer.Get(),
		0,
		nullptr,
		boneMatrices,
		0,
		0
	);

	ID3D11Buffer* buffer = m_pBoneMatrixBuffer.Get();

	Renderer::GetDeviceContext()->VSSetConstantBuffers(
		5,
		1,
		&buffer
	);
}