namespace Picture {
constexpr int width=1280,height=720;
struct Transfer {
    int token=0;
    std::vector<uint32_t> pixels;
    static int Hex(char c){return c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:-1;}
    bool Append(int key,int offset,const std::string& data){
        if(key<=0||offset<0||data.empty()||data.size()>49152||data.size()%6)return false;
        if(!offset){token=key;pixels.clear();pixels.reserve(width*height);}
        if(token!=key||pixels.size()!=size_t(offset)||pixels.size()+data.size()/6>width*height)return false;
        for(size_t i=0;i<data.size();i+=6){
            uint32_t pixel=0xff000000;
            for(int j=0;j<3;j++){
                int a=Hex(data[i+2*j]),b=Hex(data[i+2*j+1]);
                if(a<0||b<0){token=0;pixels.clear();return false;}
                pixel|=uint32_t(a*16+b)<<(8*j);
            }
            pixels.push_back(pixel);
        }
        return true;
    }
    bool Take(int key,std::vector<uint32_t>& out){
        if(token!=key||!key||pixels.size()!=width*height)return false;
        out=std::move(pixels);token=0;return true;
    }
};
}
