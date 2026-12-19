    // Camera.pixelRect can be expressed in an offscreen target twice the size of
    // Screen. Map the camera's normalized rect into client coordinates exactly once.
    struct PixelRect {float x,y,w,h;};
    bool MapViewport(int cw,int ch,int sw,int sh,PixelRect pixels,PixelRect normalized,
                     bool haveNormalized,bool texture,Silhouette::Viewport& out) {
        if(cw<=0||ch<=0||sw<=0||sh<=0)return false;
        auto valid=[](PixelRect r){
            return r.w>0&&r.h>0&&r.x>=-.001f&&r.y>=-.001f&&
                   r.x+r.w<=1.001f&&r.y+r.h<=1.001f;
        };
        PixelRect r{0,0,1,1};
        if(!texture){
            if(haveNormalized&&valid(normalized))r=normalized;
            else {
                PixelRect p{pixels.x/sw,pixels.y/sh,pixels.w/sw,pixels.h/sh};
                if(valid(p))r=p;
            }
        }
        out={r.x*cw,(1-r.y-r.h)*ch,r.w*cw,r.h*ch};
        return out.width>0&&out.height>0;
    }
    // 0 auto, 1 force the Live content rectangle, 2 use the original window mapping.
    int liveMode=0;
    bool FitLive(Silhouette::Viewport& r,int w,int h,float projected,float pixels,int mode){
        if(mode==2||w<=0||h<=0)return false;
        constexpr float live=40.f/17.f;
        auto wide=[](float a){return a>2.29f&&a<2.42f;};
        float ratio=live;
        if(mode==0){
            if(r.left!=0||r.top!=0||r.width!=w||r.height!=h)return false;
            if(wide(projected))ratio=projected;
            else if(wide(pixels))ratio=pixels;
            else return false;
        }
        float width=std::min(float(w),h*ratio),height=std::min(float(h),w/ratio);
        r={(w-width)*.5f,(h-height)*.5f,width,height};
        return true;
    }
    // Solve two homogeneous clip positions at once. Sampling the near plane and
    // mid-depth avoids an infinite far plane. Works for perspective and ortho.
    bool ClientRay(const Silhouette::Matrix& m,const Silhouette::Viewport& r,POINT pt,Ray& ray){
        if(!(r.width>0&&r.height>0))return false;
        double u=(pt.x+.5-r.left)/r.width,v=(pt.y+.5-r.top)/r.height;
        if(u<0||u>=1||v<0||v>=1)return false;
        double rows[4][6]{};
        for(int i=0;i<4;++i)for(int j=0;j<4;++j)rows[i][j]=m.a[i+4*j];
        rows[0][4]=rows[0][5]=u*2-1;
        rows[1][4]=rows[1][5]=1-v*2;
        rows[2][4]=-1;
        rows[3][4]=rows[3][5]=1;
        for(int j=0;j<4;++j){
            int pivot=j;
            for(int i=j+1;i<4;++i)if(std::abs(rows[i][j])>std::abs(rows[pivot][j]))pivot=i;
            if(!(std::abs(rows[pivot][j])>1e-14))return false;
            if(j!=pivot)std::swap(rows[pivot],rows[j]);
            double divisor=rows[j][j];
            for(auto& val:rows[j])val/=divisor;
            for(int i=0;i<4;++i)if(i!=j){
                double factor=rows[i][j];
                for(int k=j;k<6;++k)rows[i][k]-=factor*rows[j][k];
            }
        }
        if(std::abs(rows[3][4])<1e-14||std::abs(rows[3][5])<1e-14)return false;
        double p[3],d[3],sum=0;
        for(int i=0;i<3;++i){
            p[i]=rows[i][4]/rows[3][4];
            d[i]=rows[i][5]/rows[3][5]-p[i];
            sum+=d[i]*d[i];
            if(!std::isfinite(p[i])||std::abs(p[i])>1e20)return false;
        }
        if(!(sum>1e-24)||!std::isfinite(sum))return false;
        double len=std::sqrt(sum);
        ray={{float(p[0]),float(p[1]),float(p[2])},{float(d[0]/len),float(d[1]/len),float(d[2]/len)}};
        return true;
    }
