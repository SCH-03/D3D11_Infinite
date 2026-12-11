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


HRESULT InitializeD3D11(HWND _hwnd)
{
    // 스왑체인 속성값 설정
    DXGI_SWAP_CHAIN_DESC swapChainDesc;

    ZeroMemory(&swapChainDesc, sizeof(swapChainDesc));    // ZeroMemory : 메모리 블럭을 0으로 채움.

    // 버퍼 사이즈 지정
    // 현재는 Clear로 지워주고만 있어서 Width와 Height 값을 수정해줘도 확인이 불가능한듯하다.
    // 아마 실제로 Draw하는 일이 생기면 확인가능 할듯함.
    swapChainDesc.BufferDesc.Width  = 960;      // 해상도 너비
    swapChainDesc.BufferDesc.Height = 480;      // 해상도 높이

    // 주사율 설정
    swapChainDesc.BufferDesc.RefreshRate.Numerator      = 60;    // 새로고침 빈도
    swapChainDesc.BufferDesc.RefreshRate.Denominator    = 1;   // 

    // 포맷
    // DXGI_FORMAT_R8G8B8A8_UNORM: 각 색 채널에 대해 8비트 및 8비트 알파를 지원하는 4개 구성 요소의 32비트 부호 없는 정규화된 정수 형식입니다.
    swapChainDesc.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;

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



    return hr;

}



// 더블 버퍼링을 사용하기 때문에 백버퍼에서 그려진 내용을 프론트버퍼로 옮기는 것이 기본 개념. 매 프레임 이 작업이 반복된다.
void Render()
{
    // 디바이스 컨텍스트에서 OM 에서 사용할 렌더타겟 지정
    _deviceContext->OMSetRenderTargets(
        1,
        _renderTargetView.GetAddressOf(),
        nullptr
    );


    float _clearColor[4] = { 1.0f, 1.0f, 1.0f, 1.0f };

    // 렌더타겟 뷰 초기화 : 이전 프레임에 그려진 내용 초기화 작업
    _deviceContext->ClearRenderTargetView(
        _renderTargetView.Get(),
        _clearColor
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

    D3D11_VIEWPORT _viewport;
    _viewport.TopLeftX = 100;         // 윈도우 창 해상도 기준   
    _viewport.TopLeftY = 100;         // 윈도우 창 해상도 기준
    _viewport.Width = 0;
    _viewport.Height = 0;
    _viewport.MinDepth = 0;
    _viewport.MaxDepth = 0;

    _deviceContext->RSSetViewports(1, &_viewport);  // 뷰포트 개수 와 뷰포트 구조체 배열


    // 무언가 렌더링 작업 진행....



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
    if (_renderTargetView) _renderTargetView->Release();          // 렌더 타겟 뷰 해제
    if (_swapChain) _swapChain->Release();                        // swap chain 해제
    if (_deviceContext) _deviceContext->Release();                // GPU 컨텍스트 해제
    if (_device) _device->Release();                              // GPU 장치 해제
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
    int monitorWidth = 2560;
    int monitorHeight = 1440;

    int winWidth = 1280;
    int winHeight = 960;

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
    if (InitializeD3D11(hwnd))     // Direct3D11 초기화 실행
        return - 1;     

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


    Cleanup();      // D3D11에서 사용한 리소스 해제(GPU 리소스 정리 메모리 누수 방지)

    return 0;
}







