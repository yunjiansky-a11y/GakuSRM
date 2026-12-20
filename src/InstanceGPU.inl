// Private device, no shared Unity context, swap chain, hooks or game materials.
namespace Seg {
template<class T> struct Com {
    T* p{};
    Com()=default;
    Com(const Com&)=delete;
    ~Com(){if(p)p->Release();}
    T* operator->(){return p;}
};
struct Library {
    HMODULE h;
    ~Library(){if(h)FreeLibrary(h);}
};
// One instance per independent draw stream. The click worker keeps its 1x1 targets.
struct Pipeline {
    static constexpr UINT capacity=3*32768;
    Library lib{LoadLibraryExW(L"d3d11.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32)};
    Library fx{LoadLibraryExW(L"d3dcompiler_47.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32)};
    Com<ID3D11Device> device;
    Com<ID3D11DeviceContext> ctx;
    Com<ID3DBlob> vs,ps;
    Com<ID3D11VertexShader> vert;
    Com<ID3D11PixelShader> frag;
    Com<ID3D11InputLayout> layout;
    Com<ID3D11Texture2D> colour,depth,read;
    Com<ID3D11RenderTargetView> target;
    Com<ID3D11DepthStencilView> z;
    Com<ID3D11RasterizerState> rs;
    Com<ID3D11Buffer> vb;
    std::vector<Vertex> batch;
    std::vector<Silhouette::V4> v;
    bool Init(int w,int h,std::string& stage){
        stage="runtime";
        if(!lib.h||!fx.h)return false;
        auto create=reinterpret_cast<decltype(&D3D11CreateDevice)>(GetProcAddress(lib.h,"D3D11CreateDevice"));
        auto compile=reinterpret_cast<decltype(&D3DCompile)>(GetProcAddress(fx.h,"D3DCompile"));
        if(!create||!compile)return false;
        stage="device";
        D3D_FEATURE_LEVEL level=D3D_FEATURE_LEVEL_11_0;
        if(FAILED(create(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,0,&level,1,D3D11_SDK_VERSION,&device.p,nullptr,&ctx.p)))return false;
        stage="shaders";
        static constexpr char shader[]=R"(
        struct V { float4 p : SV_POSITION; nointerpolation uint id : TEXCOORD0; };
        V vs(float4 p : POSITION, uint id : TEXCOORD0){V o; o.p=p; o.id=id; return o;}
        uint ps(V v) : SV_Target0 {return v.id;}
        )";
        if(FAILED(compile(shader,sizeof(shader)-1,nullptr,nullptr,nullptr,"vs","vs_5_0",0,0,&vs.p,nullptr))||
           FAILED(compile(shader,sizeof(shader)-1,nullptr,nullptr,nullptr,"ps","ps_5_0",0,0,&ps.p,nullptr)))return false;
        D3D11_INPUT_ELEMENT_DESC fields[]={{"POSITION",0,DXGI_FORMAT_R32G32B32A32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"TEXCOORD",0,DXGI_FORMAT_R32_UINT,0,16,D3D11_INPUT_PER_VERTEX_DATA,0}};
        if(FAILED(device->CreateVertexShader(vs->GetBufferPointer(),vs->GetBufferSize(),nullptr,&vert.p))||
           FAILED(device->CreatePixelShader(ps->GetBufferPointer(),ps->GetBufferSize(),nullptr,&frag.p))||
           FAILED(device->CreateInputLayout(fields,2,vs->GetBufferPointer(),vs->GetBufferSize(),&layout.p)))return false;
        stage="targets";
        D3D11_TEXTURE2D_DESC t{};
        t.Width=w;t.Height=h;t.MipLevels=t.ArraySize=t.SampleDesc.Count=1;
        t.Format=DXGI_FORMAT_R32_UINT;t.BindFlags=D3D11_BIND_RENDER_TARGET;
        if(FAILED(device->CreateTexture2D(&t,nullptr,&colour.p))||
           FAILED(device->CreateRenderTargetView(colour.p,nullptr,&target.p)))return false;
        t.BindFlags=0;t.Usage=D3D11_USAGE_STAGING;t.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
        if(FAILED(device->CreateTexture2D(&t,nullptr,&read.p)))return false;
        t.Format=DXGI_FORMAT_D32_FLOAT;t.BindFlags=D3D11_BIND_DEPTH_STENCIL;t.Usage=D3D11_USAGE_DEFAULT;t.CPUAccessFlags=0;
        if(FAILED(device->CreateTexture2D(&t,nullptr,&depth.p))||
           FAILED(device->CreateDepthStencilView(depth.p,nullptr,&z.p)))return false;
        D3D11_RASTERIZER_DESC rd{};rd.FillMode=D3D11_FILL_SOLID;rd.CullMode=D3D11_CULL_NONE;rd.DepthClipEnable=TRUE;
        if(FAILED(device->CreateRasterizerState(&rd,&rs.p)))return false;
        D3D11_BUFFER_DESC desc{};
        desc.ByteWidth=capacity*sizeof(Vertex);desc.Usage=D3D11_USAGE_DYNAMIC;
        desc.BindFlags=D3D11_BIND_VERTEX_BUFFER;desc.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;
        if(FAILED(device->CreateBuffer(&desc,nullptr,&vb.p)))return false;
        batch.reserve(capacity);
        return true;
    }
    bool Draw(const Frame& f,std::vector<int>& ids,std::string& stage){
        batch.clear();
        D3D11_VIEWPORT viewport{f.rect.left,f.rect.top,f.rect.width,f.rect.height,0,1};
        ctx->RSSetViewports(1,&viewport);ctx->RSSetState(rs.p);
        ctx->OMSetRenderTargets(1,&target.p,z.p);
        float zero[4]{};ctx->ClearRenderTargetView(target.p,zero);
        ctx->ClearDepthStencilView(z.p,D3D11_CLEAR_DEPTH,1,0);
        ctx->VSSetShader(vert.p,nullptr,0);ctx->PSSetShader(frag.p,nullptr,0);
        ctx->IASetInputLayout(layout.p);ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        stage="geometry";
        UINT stride=sizeof(Vertex),offset=0;
        ctx->IASetVertexBuffers(0,1,&vb.p,&stride,&offset);
        auto flush=[&]{
            if(batch.empty())return true;
            D3D11_MAPPED_SUBRESOURCE map{};
            if(FAILED(ctx->Map(vb.p,0,D3D11_MAP_WRITE_DISCARD,0,&map)))return false;
            memcpy(map.pData,batch.data(),batch.size()*sizeof(Vertex));ctx->Unmap(vb.p,0);
            ctx->Draw(UINT(batch.size()),0);batch.clear();return true;
        };
        unsigned label=0;
        for(auto& o:f.objects){
            ++label;if(!o.skipped.empty())continue;
            auto m=f.vp*o.mesh.model;
            auto& indices=o.mesh.indices;
            v.clear();v.reserve(o.mesh.vertices.size());
            for(auto p:o.mesh.vertices)v.push_back(m.mul({p.x,p.y,p.z,1}));
            for(size_t j=0;j+2<indices.size();j+=3){
                auto a=indices[j],b=indices[j+1],c=indices[j+2];
                if(a>=v.size()||b>=v.size()||c>=v.size()||!Silhouette::Finite(v[a])||
                   !Silhouette::Finite(v[b])||!Silhouette::Finite(v[c]))continue;
                for(auto i:{a,b,c})batch.push_back(ToGpu(v[i],label));
                if(batch.size()==capacity&&!flush())return false;
            }
    }
        if(!flush())return false;
        stage="readback";
        ctx->OMSetRenderTargets(0,nullptr,nullptr);
        ctx->CopyResource(read.p,colour.p);
        ids.resize(size_t(f.w)*f.h);
        D3D11_MAPPED_SUBRESOURCE map{};
        if(FAILED(ctx->Map(read.p,0,D3D11_MAP_READ,0,&map)))return false;
        for(int y=0;y<f.h;y++)memcpy(ids.data()+size_t(y)*f.w,static_cast<const uint8_t*>(map.pData)+size_t(y)*map.RowPitch,f.w*4);
        ctx->Unmap(read.p,0);
        return true;
    }
};
bool Gpu(const Frame& f,std::vector<int>& ids,std::string& stage){
    Pipeline pipeline;
    return pipeline.Init(f.w,f.h,stage)&&pipeline.Draw(f,ids,stage);
}
}
