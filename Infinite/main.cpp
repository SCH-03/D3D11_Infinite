// 초기화 https://pub-repository.tistory.com/m/96

#include <d3d11.h>
#include <dxgi.h>
#include <d3dcompiler.h>	// HLSL
#include <directxmath.h>	

#include <wrl.h>		    //윈도우 런타임 C++ 템플릿 라이브러리


// 전처리 지시자 사용 #pragma comment
// 소스코드 내에서 명시적으로 정의를 하여 라이브러리 링크를 시켜줄수있음.
#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "d3dcompiler.lib")

#define PI 3.141592653589




using namespace DirectX;
using namespace Microsoft::WRL;



Microsoft::WRL::ComPtr<ID3D11Device> _device = nullptr;	// 주로 기능 지원 및 점검, 자원 할당에 사용
ComPtr<ID3D11DeviceContext> _deviceContext = nullptr;	// 렌더링 대상을 설정하고 필요한 자원을 렌더링 파이프 라인에 추가하며, GPU가 수행할 렌더링 명령들을 제어할 때 사용.

// DXGI는 DX11 등의 그래픽 라이브러리의 기능들이나 다른 애플리케이션 으로부터 오는 기능을 받아 
// 커널모드 드라이버나 시스템 하드웨어와 통신하는 역할을 함. https://learn.microsoft.com/ko-kr/windows/win32/direct3ddxgi/d3d10-graphics-programming-guide-dxgi
// D3D11CreateDeviceAndSwapChain 함수(d3d11.h) : https://learn.microsoft.com/ko-kr/windows/win32/api/d3d11/nf-d3d11-d3d11createdeviceandswapchain
ComPtr<IDXGISwapChain> _swapChain = nullptr;	


// 렌더타겟 뷰
// 스왑체인으로부터 백버퍼를 얻어서 이 백버퍼를 보는 렌더 타겟 뷰를 만들어 사용.
ComPtr<ID3D11RenderTargetView> _renderTargetView;


// 백버퍼를 ID3D11Texture2D로 받아오기
ComPtr<ID3D11Texture2D> backBuffer = nullptr;




// 정점 구조체
// 위치 등 다양한 데이터가 추가될 수 있음.
typedef struct
{
    XMFLOAT3 pos;   // x, y, z
    XMFLOAT4 color; // r, g, b, a
} vertex_t;


// 상수버퍼 구조체
typedef struct
{
    XMMATRIX worldMatrix;
    XMMATRIX viewMatrix;
    XMMATRIX projectionMatrix;

    XMMATRIX transform; // 정점 변환용 행렬
    //XMMATRIX scale;
} constant_buffer_t;

// 셰이더 저장 객체
static ID3D11VertexShader* _vertexShader;
static ID3D11PixelShader* _pixelShader;


// 버퍼 저장 객체
static ID3D11Buffer* _vertexBuffer;
static ID3D11Buffer* _indexBuffer;
static ID3D11Buffer* _constantBuffer;

static constant_buffer_t s_constantBuffer;

HRESULT InitializeD3D11(HWND _hwnd)
{
    // 스왑체인 속성값 설정
    DXGI_SWAP_CHAIN_DESC swapChainDesc;

    ZeroMemory(&swapChainDesc, sizeof(swapChainDesc));    // ZeroMemory : 메모리 블럭을 0으로 채움.

    // 버퍼 사이즈 지정
    // 현재는 Clear로 지워주고만 있어서 Width와 Height 값을 수정해줘도 확인이 불가능한듯하다.
    // 아마 실제로 Draw하는 일이 생기면 확인가능 할듯함.
    // viewport에 그려진(매핑된) 화면 기반으로 잘라올 영역을 정함.
    // 이후 window 비율에 맞게 늘리거나 줄임. -> 줄이지는 않는걸로 보임.
    
    // 너비를 0으로 지정하면 런타임은 출력 창에서 너비를 가져와 할당.
    // 높이를 0으로 지정하면 런타임은 출력 창에서 높이를 가져와 할당.
    swapChainDesc.BufferDesc.Width  = 0;      // 해상도 너비
    swapChainDesc.BufferDesc.Height = 0;      // 해상도 높이

    // 주사율 설정
    swapChainDesc.BufferDesc.RefreshRate.Numerator      = 60;    // 새로고침 빈도
    swapChainDesc.BufferDesc.RefreshRate.Denominator    = 1;   // 

    // 포맷
    // DXGI_FORMAT_R8G8B8A8_UNORM: 각 색 채널에 대해 8비트 및 8비트 알파를 지원하는 4개 구성 요소의 32비트 부호 없는 정규화된 정수 형식.
    //swapChainDesc.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    swapChainDesc.BufferDesc.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;
    
    // 화면 출력 방식 지정 - 스캔라인의 방향 정하기
    // DXGI_MODE_SCANLINE_ORDER_UNSPECIFIED이면 위에서부터 한줄씩 차례로 출력함
    swapChainDesc.BufferDesc.ScanlineOrdering = DXGI_MODE_SCANLINE_ORDER_UNSPECIFIED;

    // 디스플레이 비례모드
    // DXGI_MODE_SCALING_UNSPECIFIED이면 스케일링 지정하지 않음
    // DXGI_MODE_SCALING_CENTERED이면 디스플레이 중앙에 위치
    // DXGI_MODE_SCALING_STRETCHED이면 스트레치 시킴
    swapChainDesc.BufferDesc.Scaling = DXGI_MODE_SCALING_UNSPECIFIED;


    // 멀티 샘플링 관련 설정
    swapChainDesc.SampleDesc.Count = 1;
    swapChainDesc.SampleDesc.Quality = 0;


    // 버퍼 사용 용도 설정: 최종 화면 그리기
    swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;    // 버퍼의 사용용도 현재는 화면에 출력하기 위한 백버퍼로 설정.
    swapChainDesc.BufferCount = 1;                                  // 스왑체인이 사용할 버퍼 개수를 지정 ex) 더블 버퍼링의 경우 2
    swapChainDesc.OutputWindow = _hwnd;                             // 렌더링 결과를 표시할 윈도우 핸들
    swapChainDesc.Windowed = true;                                  // 창모드 여부
    swapChainDesc.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;            // 스왑 후에 백버퍼의 콘텐츠를 삭제하게 된다.




   /* 
   HRESULT D3D11CreateDeviceAndSwapChain(
        [in, optional]  IDXGIAdapter * pAdapter,
        D3D_DRIVER_TYPE            DriverType,
        HMODULE                    Software,
        UINT                       Flags,
        [in, optional]  const D3D_FEATURE_LEVEL * pFeatureLevels,
        UINT                       FeatureLevels,
        UINT                       SDKVersion,
        [in, optional]  const DXGI_SWAP_CHAIN_DESC * pSwapChainDesc,
        [out, optional] IDXGISwapChain * *ppSwapChain,
        [out, optional] ID3D11Device * *ppDevice,
        [out, optional] D3D_FEATURE_LEVEL * pFeatureLevel,
        [out, optional] ID3D11DeviceContext * *ppImmediateContext
    );
    */

    // 디바이스, 디바이스 컨텍스트, 스왑체인 생성.
    HRESULT hr = ::D3D11CreateDeviceAndSwapChain(
        nullptr,
        D3D_DRIVER_TYPE_HARDWARE,
        nullptr,
        0,
        nullptr,
        0,
        D3D11_SDK_VERSION,
        &swapChainDesc,
        _swapChain.GetAddressOf(),
        _device.GetAddressOf(),
        nullptr,
        _deviceContext.GetAddressOf()
    );

    assert(SUCCEEDED(hr));

    // 스왑체인에서 백 버퍼 포인터 가져와서 backBuffer에 저장.
    // 버퍼는 2차원 모니터 이기 때문에 ID3D11Texture2D 인터페이스로 되어있음.
    // 스왑체인은 buffer들을 갖고있는 컬렉터
    hr = _swapChain->GetBuffer(
        0,                                  // desc.BufferCount 가 1이라 0번쩌 버퍼를 지정
        __uuidof(ID3D11Texture2D),          // 텍스처 타입 지정
        (void**)backBuffer.GetAddressOf()   // 저장할 백버퍼 주소
    );

    //CHECK(hr);


    // 렌더타겟 뷰 생성.
    hr = _device->CreateRenderTargetView(
        backBuffer.Get(),                   // 렌더타겟 뷰가 접근할 리소스
        nullptr,                            // NULL을 사용하여 리소스 생성 시점의 포맷을 그대로 사용하도록 지정 (Texture2D)
        _renderTargetView.GetAddressOf()    // 렌더타겟 뷰 인더페이스 저장할 변수
    );

    // 디바이스 컨텍스트에서 OM 에서 사용할 렌더타겟 지정
    _deviceContext->OMSetRenderTargets(
        1,
        _renderTargetView.GetAddressOf(),
        nullptr
    );


    // 뷰포트 설정
    // 뷰포트는 렌더 타겟의 렌더링 영역에 대한 설정이다. 렌더타겟의 넓이, 높이, 깊이 등
    // 뷰포트는 각 렌더 타겟마다 별도로 존재해야 함.
    // 현재는 렌더 타겟을 HWND 핸들러 초기화 과정에서 설정한 값과 동일하게 설정했다고 가정.

   /* typedef struct D3D11_VIEWPORT {
        FLOAT TopLeftX;
        FLOAT TopLeftY;
        FLOAT Width;
        FLOAT Height;
        FLOAT MinDepth;
        FLOAT MaxDepth;
    } D3D11_VIEWPORT;*/

    // NDC->viewport 이기 때문에
    // 계산된 Pixel이 viewport에 먼저 그려진다. 이후 backbuffer(현재는 swapchain)
    D3D11_VIEWPORT _viewport;
    _viewport.TopLeftX = 0;         // 윈도우 창 해상도 기준   
    _viewport.TopLeftY = 0;         // 윈도우 창 해상도 기준
    _viewport.Width = 1280;
    _viewport.Height = 720;
    _viewport.MinDepth = 0;
    _viewport.MaxDepth = 0;         //3d의 경우 1 (DX - 0~1(z))

    // 뷰포트 배열을 파이프라인의 래스터라이저 단계에 바인딩합니다
    _deviceContext->RSSetViewports(1, &_viewport);  // 뷰포트 개수 와 뷰포트 구조체 배열
    // 다수의 뷰포트를 활용하면 서로 다른 화면이 표시되는 2인용 게임, UI컨트롤 등의 기능을 구현할 수 있다.








    // 셰이더, 컴파일 오류를 받을 이진 개체
    ID3DBlob* pVertexShaderBlob = nullptr;
    ID3DBlob* pPixelShaderBlob = nullptr;
    ID3DBlob* pErrorBlob = nullptr;

    // 정점 셰이더 컴파일
    hr = D3DCompileFromFile(
        TEXT("VertexShader.hlsl"),          // 셰이더 코드가 포함된 파일이름
        nullptr,                            // 셰이더 매크로를 정의하는 구조체 포인터
        nullptr,                            // 셰이더 컴파일러가 include 파일 처리에 사용하는 인터페이스 포인터
        "VSmain",                           // 진입점
        "vs_5_0",                           // 버전
        0,                                  // 컴파일 옵션
        0,                                  // 컴파일 옵션 2
        &pVertexShaderBlob,                 // 컴파일된 셰이더 데이터 포인터를 받을 주소
        &pErrorBlob                         // 컴파일 에러 데이터 포인터를 받을 주소
    );
    // blob :  Binary Large Object 바이너리 형태로 큰 객체를 저장.
    assert(SUCCEEDED(hr));

    hr = _device->CreateVertexShader(
        pVertexShaderBlob->GetBufferPointer(),      // 컴파일된 셰이더 데이터 포인터
        pVertexShaderBlob->GetBufferSize(),         // 셰이더 데이터 길이
        nullptr,                                    // 셰이더 동적링크 관련 인터페이스 포인터
        &_vertexShader                             // 정점 셰이더 인터페이스를 받을 주소
    );
    assert(SUCCEEDED(hr));

    // hlsl -> Blob -> shader객체(spVertexShader)

    hr = D3DCompileFromFile(
        TEXT("PixelShader.hlsl"),
        nullptr,
        nullptr,
        "PSmain",
        "ps_5_0",
        0,
        0,
        &pPixelShaderBlob,
        &pErrorBlob
    );
    assert(SUCCEEDED(hr));

    hr = _device->CreatePixelShader(
        pPixelShaderBlob->GetBufferPointer(),
        pPixelShaderBlob->GetBufferSize(),
        nullptr,
        &_pixelShader
    );
    assert(SUCCEEDED(hr));


    // GPU에게 정점의 정보를 알려주기 위한 구조체 초기화
    D3D11_INPUT_ELEMENT_DESC vertexLayoutDescForPos;
    vertexLayoutDescForPos.SemanticName = "POSITION";                     // 데이터 용도
    vertexLayoutDescForPos.SemanticIndex = 0;                             // 용도가 겹칠경우 사용할 색인 번호
    vertexLayoutDescForPos.Format = DXGI_FORMAT_R32G32B32_FLOAT;          // 데이터 용도 , 스왑체인의 포맷가 다르면?
    vertexLayoutDescForPos.InputSlot = 0;                                 // 버퍼의 슬롯 번호
    vertexLayoutDescForPos.AlignedByteOffset = 0;                         // 구조체에서 요소의 시작 위치 (바이트 단위)
    vertexLayoutDescForPos.InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;  // 입력 데이터 분류법
    vertexLayoutDescForPos.InstanceDataStepRate = 0;                      // 인스턴싱에 사용할 배수

    D3D11_INPUT_ELEMENT_DESC vertexLayoutDescForColor;
    vertexLayoutDescForColor.SemanticName = "COLOR";                     
    vertexLayoutDescForColor.SemanticIndex = 0;                          
    vertexLayoutDescForColor.Format = DXGI_FORMAT_R32G32B32A32_FLOAT;       
    vertexLayoutDescForColor.InputSlot = 0;                              
    vertexLayoutDescForColor.AlignedByteOffset = 12;     // color 데이터 앞에있는 pos 데이터 크기                      
    vertexLayoutDescForColor.InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
    vertexLayoutDescForColor.InstanceDataStepRate = 0;                   

    // 파이프라인에 전송할 레이아웃 배열
    D3D11_INPUT_ELEMENT_DESC layoutArr[] = {
        vertexLayoutDescForPos,
        vertexLayoutDescForColor
    };

    // 파이프라인에서 사용할 레이아웃 생성
    // 입력 어셈블러(IA) 단계에서 바인딩 되어야한다.
    /* 
    셰이더 서명(shader signature)에서 입력 레이아웃 개체를 만들면 입력 레이아웃 개체를 동일한 입력 서명(의미 체계 포함)이 있는 다른 셰이더와 함께 다시 사용할 수 있습니다.
    이렇게 하면 동일한 입력을 사용하는 많은 셰이더로 작업할 때 입력 레이아웃 개체 만들기가 간소화됩니다.
    */
    // pos, color 일떄 CreateInputLayout 실패
    // float4 pos : POSITIONT; POSITIONT로 셰이더에서 구조체의 시멘틱이 잘못되었었음
    // 셰이더 구조체의 시멘틱이 잘못되도 Layout 생성이 실패할 수 있다.
    ID3D11InputLayout* pVertexLayout = nullptr;
    hr = _device->CreateInputLayout(
        layoutArr,                                  // 레이아웃 배열
        ARRAYSIZE(layoutArr),                       // 레이아웃 배열 크기
        pVertexShaderBlob->GetBufferPointer(),      // 컴파일된 셰이더 포인터
        pVertexShaderBlob->GetBufferSize(),         // 셰이더 데이터의 크기
        &pVertexLayout                              // 생성된 레이아웃을 포인터로 받을 주소
    );
    assert(SUCCEEDED(hr));


    // 정점 레이아웃 설정
    _deviceContext->IASetInputLayout(pVertexLayout);

    // 사용이 끝났으니 해제
    pVertexShaderBlob->Release();
	pVertexShaderBlob = nullptr;

	pPixelShaderBlob->Release();
	pPixelShaderBlob = nullptr;

	pVertexLayout->Release();
	pVertexLayout = nullptr;

    vertex_t vertices[] = {

        // 앞면
       
        // 왼손좌표계 기준 시계방향으로 감기는 정점 구성임에도 컬링되고있음.
        // 정점 3개를 Draw했을때는 오른쪽 위 앞면이 회전되어 뒷면이 됐을때 컬링 되는데
        // 정점 6개를 Draw했을때는 컬링되지않고 뒷면이라도 그려지고 있음.
        // 데이터 겹침으로 6개의 정점 데이터가 아닌 5개의 정점데이터로 삼각형 2개를 그리고있음.
        // D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP이었어서 그랬다.
        // STRIP 방식은 4번째 정점부터 이전 정점 데이터(v1, v2)를 재활용하여 삼각형을 그린다.
        // 컬링됐던 이유는 v5일때 v5->v4->v3순으로 삼각형을 그려서 뒷면으로 판단된걸로 보인다.
        { { -1.f, 1.f, -1.f }, { 0.f, 1.f, 0.f, 1.f} },     // 앞 왼쪽 위     0
        { { 1.f, -1.f, -1.f }, { 1.f, 0.f, 0.f, 1.f} },     // 앞 오른쪽 아래 1  
        { { -1.f, -1.f, -1.f }, { 0.f, 0.f, 1.f, 1.f} },    // 앞 왼쪽 아래   2   

        { { -1.f, 1.f, -1.f }, { 0.f, 1.f, 0.f, 1.f} },     // 앞 왼쪽 위     3  
        { { 1.f, 1.f, -1.f }, { 0.f, 0.f, 0.f, 1.f} },      // 앞 오른쪽 위   4
        { { 1.f, -1.f, -1.f }, { 1.f, 0.f, 0.f, 1.f} },     // 앞 오른쪽 아래 5

       
        // 뒷면
        { { 1.f, 1.f, 1.f }, { 1.f, 1.f, 0.f, 1.f} },       // 뒤 오른쪽 위   6
        { { -1.f, 1.f, 1.f }, { 0.f, 1.f, 1.f, 1.f} },      // 뒤 왼쪽 위     7
        { { 1.f, -1.f, 1.f }, { 1.f, 0.f, 1.f, 1.f} },      // 뒤 오른쪽 아래 8

        { { -1.f, 1.f, 1.f }, { 0.f, 1.f, 1.f, 1.f} },      // 뒤 왼쪽 위      9
        { { -1.f, -1.f, 1.f }, { 1.f, 1.f, 1.f, 1.f} },     // 뒤 왼쪽 아래    10
        { { 1.f, -1.f, 1.f }, { 1.f, 0.f, 1.f, 1.f} },      // 뒤 오른쪽 아래  11

        // 윗면
        { { 1.f, 1.f, -1.f }, { 0.f, 0.f, 0.f, 1.f} },      // 앞 오른쪽 위
        { { -1.f, 1.f, -1.f }, { 0.f, 1.f, 0.f, 1.f} },     // 앞 왼쪽 위
        { { 1.f, 1.f, 1.f }, { 1.f, 1.f, 0.f, 1.f} },       // 뒤 오른쪽 위

        { { 1.f, 1.f, 1.f }, { 1.f, 1.f, 0.f, 1.f} },       // 뒤 오른쪽 위
        { { -1.f, 1.f, -1.f }, { 0.f, 1.f, 0.f, 1.f} },     // 앞 왼쪽 위
        { { -1.f, 1.f, 1.f }, { 0.f, 1.f, 1.f, 1.f} },      // 뒤 왼쪽 위

        // 아랫면
        { { 1.f, -1.f, -1.f }, { 1.f, 0.f, 0.f, 1.f} },     // 앞 오른쪽 아래
        { { 1.f, -1.f, 1.f }, { 1.f, 0.f, 1.f, 1.f} },      // 뒤 오른쪽 아래
        { { -1.f, -1.f, -1.f }, { 0.f, 0.f, 1.f, 1.f} },    // 앞 왼쪽 아래

        { { 1.f, -1.f, 1.f }, { 1.f, 0.f, 1.f, 1.f} },      // 뒤 오른쪽 아래
        { { -1.f, -1.f, 1.f }, { 1.f, 1.f, 1.f, 1.f} },     // 뒤 왼쪽 아래
        { { -1.f, -1.f, -1.f }, { 0.f, 0.f, 1.f, 1.f} },    // 앞 왼쪽 아래

        // 오른쪽
        { { 1.f, 1.f, -1.f }, { 0.f, 0.f, 0.f, 1.f} },      // 앞 오른쪽 위
        { { 1.f, 1.f, 1.f }, { 1.f, 1.f, 0.f, 1.f} },       // 뒤 오른쪽 위
        { { 1.f, -1.f, -1.f }, { 1.f, 0.f, 0.f, 1.f} },     // 앞 오른쪽 아래

        { { 1.f, 1.f, 1.f }, { 1.f, 1.f, 0.f, 1.f} },       // 뒤 오른쪽 위
        { { 1.f, -1.f, 1.f }, { 1.f, 0.f, 1.f, 1.f} },      // 뒤 오른쪽 아래
        { { 1.f, -1.f, -1.f }, { 1.f, 0.f, 0.f, 1.f} },     // 앞 오른쪽 아래

        // 왼쪽
        { { -1.f, 1.f, -1.f }, { 0.f, 1.f, 0.f, 1.f} },     // 앞 왼쪽 위
        { { -1.f, -1.f, -1.f }, { 0.f, 0.f, 1.f, 1.f} },    // 앞 왼쪽 아래
        { { -1.f, 1.f, 1.f }, { 0.f, 1.f, 1.f, 1.f} },      // 뒤 왼쪽 위

        { { -1.f, 1.f, 1.f }, { 0.f, 1.f, 1.f, 1.f} },      // 뒤 왼쪽 위
        { { -1.f, -1.f, -1.f }, { 0.f, 0.f, 1.f, 1.f} },    // 앞 왼쪽 아래
        { { -1.f, -1.f, 1.f }, { 1.f, 1.f, 1.f, 1.f} },      // 뒤 왼쪽 아래


        // 인덱스 버퍼에서 사용할 정점 정보
        { { -1.f, 1.f, -1.f }, { 0.f, 1.f, 0.f, 1.f} },     // 앞 왼쪽 위     0
        { { 1.f, 1.f, -1.f }, { 0.f, 0.f, 0.f, 1.f} },      // 앞 오른쪽 위   1
        { { 1.f, -1.f, -1.f }, { 1.f, 0.f, 0.f, 1.f} },     // 앞 오른쪽 아래 2  
        { { -1.f, -1.f, -1.f }, { 0.f, 0.f, 1.f, 1.f} },    // 앞 왼쪽 아래   3   

        { { 1.f, 1.f, 1.f }, { 1.f, 1.f, 0.f, 1.f} },       // 뒤 오른쪽 위    4
        { { -1.f, 1.f, 1.f }, { 0.f, 1.f, 1.f, 1.f} },      // 뒤 왼쪽 위      5
        { { -1.f, -1.f, 1.f }, { 1.f, 1.f, 1.f, 1.f} },     // 뒤 왼쪽 아래    6
        { { 1.f, -1.f, 1.f }, { 1.f, 0.f, 1.f, 1.f} },      // 뒤 오른쪽 아래  7

    };

    WORD indices[] =
    {
        // 앞
        0, 1, 2,
        0, 2, 3,

        // 뒤
        4, 5, 6,
        4, 6, 7,

        // 왼
        5, 0, 3,
        5, 3, 6,

        // 오
        4, 2, 1,
        4, 7, 2,

        // 위
        1, 0, 5,
        1, 5, 4,

        // 아
        2, 6, 3,
        2, 7, 6,
    };

    // 정점 버퍼에 대한 정보 구조체 초기화
    /* 
    typedef enum D3D11_USAGE {
        D3D11_USAGE_DEFAULT = 0,            GPU에서 읽기 및 쓰기 엑세스가 필요한 리소스
        D3D11_USAGE_IMMUTABLE = 1,          GPU에서만 읽을 수 있는 리소스 CPU에서 엑세스 불가능
        D3D11_USAGE_DYNAMIC = 2,            GPU(읽기전용), CPU(쓰기전용)으로 엑세스 할수있는 리소스. 동적리소스-Map메서드를 사용하여 프레임당 한번 업데이트
        D3D11_USAGE_STAGING = 3             GPU에서 CPU로의 데이터 전송(복사)을 지원하는 리소스.
    };
    */

    /*
    typedef enum D3D11_BIND_FLAG {
        D3D11_BIND_VERTEX_BUFFER = 0x1L,
        D3D11_BIND_INDEX_BUFFER = 0x2L,
        D3D11_BIND_CONSTANT_BUFFER = 0x4L,
        D3D11_BIND_SHADER_RESOURCE = 0x8L,
        D3D11_BIND_STREAM_OUTPUT = 0x10L,
        D3D11_BIND_RENDER_TARGET = 0x20L,
        D3D11_BIND_DEPTH_STENCIL = 0x40L,
        D3D11_BIND_UNORDERED_ACCESS = 0x80L,
        D3D11_BIND_DECODER = 0x200L,
        D3D11_BIND_VIDEO_ENCODER = 0x400L
    };
    */
    D3D11_BUFFER_DESC vertexbufferDesc;
    vertexbufferDesc.ByteWidth = sizeof(vertices);            // 버퍼 크기
    vertexbufferDesc.Usage = D3D11_USAGE_DEFAULT;             // 버퍼 용도
    vertexbufferDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;    // 바인딩할 파이프라인
    vertexbufferDesc.CPUAccessFlags = 0;                      // CPU의 접근 권한
    vertexbufferDesc.MiscFlags = 0;                           // 리소스 옵션
    vertexbufferDesc.StructureByteStride = sizeof(vertex_t);  // 한 데이터 폭 
    
    // 초기화할 정버 버퍼 서브리소스 구조체
    // 하위 리소스를 초기화하기 위한 데이터 지정
    // 현재는 크기전달용
    // 나중에 2D 3D texture사용시 SysMemPitch, SysMemSlicePitch값을 넣어준다.
    D3D11_SUBRESOURCE_DATA vertexSubresource;

    vertexSubresource.pSysMem = vertices;       // 전송할 데이터 포인터
    vertexSubresource.SysMemPitch = 0;          // 다음 행으로 가기 위한 시스템 바이트 수
    vertexSubresource.SysMemSlicePitch = 0;     // 다음 면으로 가기 위한 시스템 바이트 수

    // 정점버퍼 생성
    hr = _device->CreateBuffer(
        &vertexbufferDesc,            // 버퍼 정보 구조체 포인터
        &vertexSubresource,     // 정점 서브리소스 포인터
        &_vertexBuffer         // 만들어진 버퍼 리소스 포인터를 받을 주소
    );
    assert(SUCCEEDED(hr));


    // 파이프라인에 정점 버퍼 설정
    UINT stride = sizeof(vertex_t);
    UINT offset = 0;

    _deviceContext->IASetVertexBuffers(
        0,                  // 슬롯번호
        1,                  // 버퍼의 개수
        &_vertexBuffer,     // 정점 버퍼
        &stride,            // 폭
        &offset             // 시작점
    );



 

    /////////////////////////
    // 인덱스 버퍼 들어갈 곳
    D3D11_BUFFER_DESC indexbufferDesc;
    indexbufferDesc.ByteWidth = sizeof(indices);           
    indexbufferDesc.Usage = D3D11_USAGE_DEFAULT;           
    indexbufferDesc.BindFlags = D3D11_BIND_INDEX_BUFFER;   
    indexbufferDesc.CPUAccessFlags = 0;                    
    indexbufferDesc.MiscFlags = 0;                         
    indexbufferDesc.StructureByteStride = sizeof(WORD);    

    D3D11_SUBRESOURCE_DATA indexSubresource;

    indexSubresource.pSysMem = indices;       
    indexSubresource.SysMemPitch = 0;         
    indexSubresource.SysMemSlicePitch = 0;    

    // 인덱스버퍼 생성
    hr = _device->CreateBuffer(
        &indexbufferDesc,    
        &indexSubresource,   
        &_indexBuffer        
    );
    assert(SUCCEEDED(hr));

    UINT a = sizeof(vertices) / sizeof(vertex_t) - 8;
    UINT idx_offset = sizeof(vertex_t) * a;
    // 파이프라인에 인덱스 버퍼 설정
    // 인덱스 버퍼의 데이터 형식을 지정합니다.인덱스 버퍼 데이터에 허용되는 유일한 형식은 16비트(DXGI_FORMAT_R16_UINT) 및 32비트(DXGI_FORMAT_R32_UINT) 정수입니다.
    _deviceContext->IASetIndexBuffer(
        _indexBuffer,                 // 인덱스 버퍼 포인터
        DXGI_FORMAT_R16_UINT,         // 데이터 포멧
        0                             // 시작점    ※ 여러 정점버퍼를 사용하는 경우에는 이 시작 인덱스 값으로 시작 offset 값을 주면 될걸로 보임.
                                      //             만약 정점버퍼 별로 정점크기가 다른 경우에는 어떻게 구분하는가?
    );
    /////////////////////////



    /////////////////////////
    // 상수 버퍼 생성 및 초기화
    // XMMatrixIdentity() : 단위행렬 반환
    s_constantBuffer.transform = XMMatrixIdentity();
    //s_constantBuffer.scale = XMMatrixIdentity();




    // 월드 변환 행렬
    s_constantBuffer.worldMatrix = XMMatrixIdentity();

    //  DX는 행렬을 row-major로 다루고, HLSL에선 column-major로 다루기에 전치로 전달하여 맞춰줘야 하기 때문이라고 한다.
    //s_constantBuffer.worldMatrix = XMMatrixTranspose(s_constantBuffer.worldMatrix);

    // 뷰 변환 행렬
    XMVECTOR eyePosiiton = XMVectorSet(0.0f, 0.5f, -20.0f, 0.0f);       // 카메라 위치
    XMVECTOR focusPosition = XMVectorSet(0.0f, 0.0f, 0.0f, 0.0f);       // 바라보는 곳
    XMVECTOR upDirection = XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f);         // 상방(up) 벡터               


    s_constantBuffer.viewMatrix = XMMatrixLookAtLH(
        eyePosiiton,
        focusPosition,
        upDirection
    );

    s_constantBuffer.viewMatrix = XMMatrixTranspose(s_constantBuffer.viewMatrix);

    // 원근 투영 변환행렬 초기화
    /*
    XMMATRIX XM_CALLCONV XMMatrixPerspectiveFovLH(
        [in] float FovAngleY,       세로각 필드 각도(라디안)
        [in] float AspectRatio,     뷰공간 X:Y의 가로세로 비율 / 화면비 종횡비
        [in] float NearZ,           근평면
        [in] float FarZ             원평면
    ) noexcept;
    */
    s_constantBuffer.projectionMatrix = XMMatrixPerspectiveFovLH(
        0.785f,
        1.3f,
        10,
        1000
    );

    s_constantBuffer.projectionMatrix = XMMatrixTranspose(s_constantBuffer.projectionMatrix);



    // 상수 버퍼에 대한 정보 구조체 초기화
    // D3D11_BUFFER_DESC.MiscFalgs
    // D3D11_BUFFER_DESC의 
    /*typedef enum D3D11_RESOURCE_MISC_FLAG {
        D3D11_RESOURCE_MISC_GENERATE_MIPS = 0x1L,               텍스처 리소스에서 ID3D11DeviceContext::GenerateMips 를 사용하여 MIP 맵 생성을 사용하도록 설정
        D3D11_RESOURCE_MISC_SHARED = 0x2L,                      둘 이상의 Direct3D 디바이스 간에 리소스 데이터 공유를 사용하도록 설정
        D3D11_RESOURCE_MISC_TEXTURECUBE = 0x4L,
        D3D11_RESOURCE_MISC_DRAWINDIRECT_ARGS = 0x10L,
        D3D11_RESOURCE_MISC_BUFFER_ALLOW_RAW_VIEWS = 0x20L,
        D3D11_RESOURCE_MISC_BUFFER_STRUCTURED = 0x40L,
        D3D11_RESOURCE_MISC_RESOURCE_CLAMP = 0x80L,
        D3D11_RESOURCE_MISC_SHARED_KEYEDMUTEX = 0x100L,
        D3D11_RESOURCE_MISC_GDI_COMPATIBLE = 0x200L,
        D3D11_RESOURCE_MISC_SHARED_NTHANDLE = 0x800L,
        D3D11_RESOURCE_MISC_RESTRICTED_CONTENT = 0x1000L,
        D3D11_RESOURCE_MISC_RESTRICT_SHARED_RESOURCE = 0x2000L,
        D3D11_RESOURCE_MISC_RESTRICT_SHARED_RESOURCE_DRIVER = 0x4000L,
        D3D11_RESOURCE_MISC_GUARDED = 0x8000L,
        D3D11_RESOURCE_MISC_TILE_POOL = 0x20000L,
        D3D11_RESOURCE_MISC_TILED = 0x40000L,
        D3D11_RESOURCE_MISC_HW_PROTECTED = 0x80000L,
        D3D11_RESOURCE_MISC_SHARED_DISPLAYABLE,
        D3D11_RESOURCE_MISC_SHARED_EXCLUSIVE_WRITER,
        D3D11_RESOURCE_MISC_NO_SHADER_ACCESS
    };*/
    // 
    // 
    //////////////////////////////
    D3D11_BUFFER_DESC constantBufferDesc;
    constantBufferDesc.ByteWidth = sizeof(constant_buffer_t); //sizeof(s_constantBuffer);
    constantBufferDesc.Usage = D3D11_USAGE_DEFAULT;                                 // GPU에서 읽기/쓰기 가능 GPU가 읽기만 하는현 상황에서는 IMMUTABLE을 사용해도 된다. 대신 CPU가 ACCESS하지 못함.
    constantBufferDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;                      // 상수 버퍼로 사용
    constantBufferDesc.CPUAccessFlags = 0;                                          // D3D11_CPU_ACCESS_WRITE, D3D11_CPU_ACCESS_READ 
    constantBufferDesc.MiscFlags = 0;           
    constantBufferDesc.StructureByteStride = sizeof(constant_buffer_t);             // 각 요소별 바이트 크기

    D3D11_SUBRESOURCE_DATA constantBufferSubresourceData;
    constantBufferSubresourceData.pSysMem = &s_constantBuffer;                      // 전송할 데이터 포인터
    constantBufferSubresourceData.SysMemPitch = 0;                                  // 텍스처의 한줄 시작부터 다음 줄 까지의 거리(바이트) / 2D 3D 텍스처 데이터에만 사용 
    constantBufferSubresourceData.SysMemSlicePitch = 0;                             // 깊이 수준의 시작부터 다음 수준까지의 거리(바이트) / 3D 텍스처 데이터에만 사용

    // 상수 버퍼 생성
    hr = _device->CreateBuffer(
        &constantBufferDesc,
        &constantBufferSubresourceData,
        &_constantBuffer
    );


    // 삼각형 그리는 방법 설정
    _deviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    //_deviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
    //_deviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_LINELIST);



    // 정점 셰이더에 설정
    _deviceContext->VSSetConstantBuffers(
        0,
        1,
        &_constantBuffer
    );

    // 픽셀 셰이더에 설정
    _deviceContext->PSSetConstantBuffers(
        0,
        1,
        &_constantBuffer
    );

    /////////////////////////

    return hr;

}



// 더블 버퍼링을 사용하기 때문에 백버퍼에서 그려진 내용을 프론트버퍼로 옮기는 것이 기본 개념. 매 프레임 이 작업이 반복된다.
void Render()
{
   

    // 무언가 렌더링 작업 진행....
    float _clearColor[4] = { 0.5f, 0.5f, 1.0f, 1.0f };

    // 렌더타겟 뷰 초기화 : 이전 프레임에 그려진 내용 초기화 작업
    _deviceContext->ClearRenderTargetView(
        _renderTargetView.Get(),            // 대상 렌더타겟 뷰
        _clearColor                         // 채울 색상
    );

    // 셰이더 설정
    // 꼭짓점 셰이더를 디바이스로 설정.
    _deviceContext->VSSetShader(
        _vertexShader,     // 설정할 정점 셰이더 NULL을 전달하면 VS 파이프라인 단계가 비활성화됨.
        nullptr,            // HLSL 클래스를 캡슐화하는 인터페이스 포인터 배열
        0                   // 배열 길이
    );

    _deviceContext->PSSetShader(
        _pixelShader,
        nullptr,
        0
    );




    // 상수 버퍼 값 업데이트
    // 변환 가중치 계산 

    // 회전
    float delta_theta = PI / 360;       // 1프레임당 1도 씩 회전    라디안값
    static float theta = 0;
    theta += delta_theta;

    // S R T
    // Scale
    s_constantBuffer.transform = XMMatrixScaling(1.0f, 1.0f, 1.0f);

    // Rotation
    s_constantBuffer.transform *= XMMatrixRotationY(theta);
    s_constantBuffer.transform *= XMMatrixRotationX(theta);

    // Translation
    //s_constantBuffer.transform *= XMMatrixTranslation(2.0, 0, 0);

    //s_constantBuffer.scale *= XMMatrixScaling(1.0f, 1.0f, 1.0f);

    // GPU에서는 열 벡터 기준을 계산하기 때문에 DX 함수로 만든 행 벡터 기준 행렬을 전치 시켜 열벡터 기준 행렬로 만든 후 전송.
    s_constantBuffer.transform = XMMatrixTranspose(s_constantBuffer.transform);
    //XMMATRIX trScale = XMMatrixTranspose(s_constantBuffer.scale);



   
    // UpdateSubresource
    // 셰이더 상수 버퍼의 경우 pDstBox 를 NULL로 설정합니다. 이 메서드를 사용하여 셰이더 상수 버퍼를 "부분적으로 업데이트할 수 없습니다".
    /*
    void UpdateSubresource(
        [in]           ID3D11Resource * pDstResource,            대상 리소스에 대한 포인터
        [in]           UINT            DstSubresource,           대상 하위 리소스를 식별하는 인덱스 - 잘 모르겠음
        [in, optional] const D3D11_BOX * pDstBox,                리소스 데이터를 복사할 대상 하위 리소스의 부분을 정의하는 상자에 대한 포인터.   - 잘 모르겠음
        [in]           const void* pSrcData,                     메모리의 원본 데이터에 대한 포인터
        [in]           UINT            SrcRowPitch,              원본 데이터의 한 행 크기
        [in]           UINT            SrcDepthPitch             원본 데이터의 깊이 조각 1개 크기
    );

    UpdateSubresource가 반환되면 메서드가 원래 콘텐츠를 이미 복사/스냅했기 때문에 애플리케이션은 pSrcData가 가리키는 데이터를 자유롭게 변경하거나 해제할 수 있습니다.
    */
    // 상수버퍼를 업데이트 하는 방법에는 UpdateSubresource와 Map/UnMap 이 있다.
    //
    _deviceContext->UpdateSubresource(
        _constantBuffer,
        0,                  
        nullptr,            // 셰이더 상수버퍼인 경우 nullptr로 
        &s_constantBuffer,
        0,
        0
    );


   /*
   그리기 호출에 대한 꼭짓점 데이터는 일반적으로 파이프라인에 바인딩된 꼭짓점 버퍼에서 가져옵니다.
    파이프라인에 바인딩된 꼭짓점 버퍼가 없더라도 SV_VertexID 시스템 값 의미 체계를 사용하여 런타임이 처리 중인 현재 꼭짓점을 확인하여 꼭짓점 셰이더에서 고유한 꼭짓점 데이터를 생성할 수 있습니다.
   */ 

    //_deviceContext->Draw(
    //    36,                      // 그릴 정점 개수
    //    0                       // 시작 오프셋
    //);

    /*
    void DrawIndexed(
        [in] UINT IndexCount,
        [in] UINT StartIndexLocation,
        [in] INT  BaseVertexLocation
    );
    */
    _deviceContext->DrawIndexed(
        36,                      // 그릴 인덱스 개수
        0,                       // GPU가 읽은 첫번째 인덱스의 위치
        36                       // 정점 버퍼에서 인덱스 버퍼가 사용할 시작 인덱스 까지의 값. 정점 버퍼가 여러개인 경우에는 정점당 크기(바이트)가 다를 수있는데 이럴때는 어떻게 구분하는가?
    );


    /*HRESULT Present(
        UINT SyncInterval,
        UINT Flags
    );*/

    /* 
    * 
    SyncInterval:
    swapChainDesc.SwapEffect가
    DXGI_SWAP_EFFECT_DISCARD 또는 DXGI_SWAP_EFFECT_SEQUENTIAL의 경우
    0   - 프레젠테이션이 즉시 발생하며 동기화가 없습니다.
    1~4 - n번째 세로 공백 이후에 프레젠테이션을 동기화합니다.

    DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL인 경우
    0   - 이전에 제공된 프레임의 남은 시간을 취소하고 최신 프레임이 대기 중인 경우 이 프레임을 삭제합니다.
    1~4 - n 개 이상의 세 로 공백에 대해 프레젠테이션을 동기화합니다.
    */

    // 백버퍼에 있는 데이터를 프론트 버퍼로 이동
    _swapChain->Present(
        1,          // VSync 사용( 1이면 모니터의 수직동기화에 맞춰 버퍼를 교체, 0이면 즉시교체)
        0           // 추가 옵션 
    );
}



// 객체 해제 함수
void Cleanup()                                         
{
    // D3D 기본 렌더링 객체 (렌더 타겟, 스왑체인, 장치 문맥, 장치)
    if (_renderTargetView) _renderTargetView->Release();          // 렌더 타겟 뷰 해제
    if (_swapChain) _swapChain->Release();                        // swap chain 해제
    if (_deviceContext) _deviceContext->Release();                // GPU 컨텍스트 해제
    if (_device) _device->Release();                              // GPU 장치 해제

    // 버퍼
    if (_vertexBuffer) _vertexBuffer->Release();                  // 정점 버퍼 해제
    if (_constantBuffer) _constantBuffer->Release();              // 상수 버퍼 해제
    if (_indexBuffer) _indexBuffer->Release();                    // 인덱스 버퍼 해제

    // 셰이더
    if (_vertexShader) _vertexShader->Release();                  // 정점 셰이더 해제
    if (_pixelShader) _pixelShader->Release();                    // 픽셀 셰이더 해제
}






// 윈도우 메시지 처리 함수
LRESULT CALLBACK WndProc(
    HWND hwnd,              // 윈도우 핸들
    UINT msg,               // 메시지 코드
    WPARAM wParam,          // 메시지에 대한 추가 정보(키보드, 마우스 클릭 등)
    LPARAM lParam           // 메시지에 대한 추가 정보
)
{
    switch (msg)                    // 메시지에 따라 처리할 작업이 달라짐
    {
    case WM_DESTROY:                // 윈도우가 파괴될때 발생하는 메시지
        Cleanup();                  // D3D11에서 사용한 리소스 해제(GPU 리소스 정리 메모리 누수 방지)
        PostQuitMessage(0);         // 메시지 루프에 WM_QUIT 메시지를 보내서 프로그램 종료를 알리는 함수
        return 0;                   // 
    }


    // 기본 윈도우 프로시저를 호출하여 처리되지 않은 메시지를 처리
    // 개발자가 직접 처리하지 않은 메시지는 운영체제가 기본적으로 처리하도록 하는 함수
    return DefWindowProc(
        hwnd,       // 핸들
        msg,        // 메시지 코드
        wParam, 
        lParam
    );
}


// 윈도우 애플리케이션 진입점 함수
int WINAPI wWinMain(
    HINSTANCE hInstance,        // 프로그램 인스턴스 핸들
    HINSTANCE,                  // 이전 인스턴스 핸들 - 16비트 Windows에서만 사용됐었음, 이제는 항상 0
    PWSTR,                      // 명령줄 인수       
    int nCmdShow                // 창의 초기 표시방법을 나타내는 정수 (ex: SW_SHOW, SW_HIDE 등)
)
{
    // 윈도우 클래스 구조체 
    /*typedef struct tagWNDCLASSA {
        UINT      style;
        WNDPROC   lpfnWndProc;
        int       cbClsExtra;
        int       cbWndExtra;
        HINSTANCE hInstance;
        HICON     hIcon;
        HCURSOR   hCursor;
        HBRUSH    hbrBackground;
        LPCSTR    lpszMenuName;
        LPCSTR    lpszClassName;
    } WNDCLASSA, * PWNDCLASSA, * NPWNDCLASSA, * LPWNDCLASSA;*/

    WNDCLASS wc = {};    
    ZeroMemory(&wc, sizeof(wc));

    wc.lpfnWndProc = WndProc;           // 윈도우 프로시저 함수 포인터 (윈도우 메시지를 처리하는 함수)
    wc.hInstance = hInstance;           // 프로그램 인스턴스 핸들
    wc.lpszClassName = L"Infinite";     // 윈도우 클래스 이름

    RegisterClass(&wc);                 // 윈도우 클래스를 등록하는 함수 


    /*HWND CreateWindowA(
        [in, optional] LPCSTR    lpClassName,
        [in, optional] LPCSTR    lpWindowName,
        [in]           DWORD     dwStyle,
        [in]           int       x,
        [in]           int       y,
        [in]           int       nWidth,
        [in]           int       nHeight,
        [in, optional] HWND      hWndParent,
        [in, optional] HMENU     hMenu,
        [in, optional] HINSTANCE hInstance,
        [in, optional] LPVOID    lpParam
    );*/
    // 윈도우 생성함수




    /////////////////////////////
    // 윈도우 창 중앙 정렬 계산
    int monitorWidth = 1920;
    int monitorHeight = 1080;

    int winWidth = 1280;
    int winHeight = 720;

    int initWinPosx = (monitorWidth - winWidth) / 2;
    int initWinPosy = (monitorHeight - winHeight) / 2;
    /////////////////////////////


    HWND hwnd = CreateWindow(
        L"Infinite",                // 윈도우 클래스 이름(Register에서 등록한 이름  wc.lpszClassName 
        L"Infinite : DX11 Study",              // 윈도우의 제목(상단에 표시되는 텍스트)
        WS_OVERLAPPEDWINDOW,        // 윈도우 스타일 (WS_OVERLAPPEDWINDOW는 일반적인 창 모양
        initWinPosx,                        // 모니터 기준 윈도우의 초기 X 위치
        initWinPosy,                        // 모니터 기준 윈도우의 초기 Y 위치
        winWidth,                   // 윈도우의 너비
        winHeight,                  // 윈도우의 높이
        nullptr,                    // 부모 윈도우 핸들
        nullptr,                    // 메뉴 핸들
        hInstance,                  // 프로그램 인스턴스 핸들
        nullptr                     // 추가 매개변수
    );

    ShowWindow(hwnd, nCmdShow);     // 윈도우를 화면에 표시하는 함수
                                    // nCmdShow 는 창의 초기 표시 방법을 나타냄.

    // 왜 S_OK가 넘어오는데 걸리지않고 넘어가는가? 반대로 적용되는 것처럼 보임.
    // S_OK	    0x0	성공.         0 false
    // S_FALSE	0x1	성공.         1 true  라서?
    // 
    // 메서드가 다른 성공 코드를 반환할 수 있으므로 항상 SUCCEEDED 또는 FAILED 매크로로 오류를 테스트하는게 좋다.
    // FAILED(InitializeD3D11(hwnd))
    // SUCCEEDED(InitializeD3D11(hwnd))

    if (FAILED(InitializeD3D11(hwnd)))     // Direct3D11 초기화 실행
        return E_FAIL;     

    MSG msg = {};                   // 윈도우 메시지를 저장하는 구조체 (윈도우 메시지 루프에서 메시지를 받아서 처리하는데 사용)

    while (msg.message != WM_QUIT)      // 프로그램이 종료될 때까지 메시지 루프를 계속 실행
    {
        if (PeekMessage(                // 메시지 큐에서 메시지 확인
            &msg,                       // 메시지를 저장할 구조체 포인터
            nullptr,                    // 윈도우 핸들(nullptr이면 모든 윈도우의 메시지를 확인)
            0,                          // 메시지 범위의 최소값(0 이면 모든 메시지 확인)  키보드나 마우스가 보낸 메시지
            0,                          // 메시지 범위의 최대값(0 이면 모든 메시지 확인)
            PM_REMOVE                   // PeekMessage 처리한 후 큐에서 메시지가 제거.
        ))
        {
            TranslateMessage(&msg);     // 키보드 입력 메시지를 문자 메시지로 변환하는 함수
            DispatchMessage(&msg);      // 메시지를 해당 윈도우 프로시저로 전달하는 함수 (WndProc 함수로 메시지를 전달하여 처리)
        }
        else
        {
            ///////////////////////////
            // D3D11
            Render();                   // 화면에 그리는 함수 (D3D11을 사용하여 화면에 그래픽을 렌더링하는 함수)   
                                        // 메시지 큐에 처리할 메시지가 없을 때 Render 함수를 호출하여 화면을 계속 업데이트 (게임루프의 핵심)
        }                               

    }



    return 0;
}







