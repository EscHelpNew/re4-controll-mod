#define SDL_MAIN_HANDLED
#include <SDL.h>
#define STB_TRUETYPE_IMPLEMENTATION
#include <stb_truetype.h>
#include "re4/installer_ui.hpp"
#include "re4/reticle_preview.hpp"
#include "re4/version.hpp"
#include "re4/input.hpp"
#include "re4/graphics_preview_image.hpp"
#include "re4/gyro_test_background.hpp"
#include "re5/gyro_test_background.hpp"
#include "re4/gyro_preview.hpp"
#include "re4/enemy_health_preview.hpp"
#include "re4/grenade_spot_preview.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <map>
#include <vector>

namespace re4 {
namespace {
constexpr int width=1280,height=720;
constexpr SDL_Color cream{220,211,184,255},muted{146,143,121,255},red{172,48,36,255};
constexpr SDL_Color panel{24,25,20,245},line{73,73,57,255},highlight{77,31,25,255};
constexpr SDL_Color gray{150,150,150,255},gray_highlight{47,47,47,255};
constexpr SDL_Color purple{156,99,218,255},purple_highlight{52,31,77,255};
const char* tr(const InstallerModel& m,const char* en,const char* ru){return m.settings.language==Language::Russian?ru:en;}
std::uint32_t next_codepoint(const char*& p){
    const unsigned char c=static_cast<unsigned char>(*p++);
    if(c<128)return c;
    unsigned count=0;std::uint32_t value=0;
    if((c&0xE0)==0xC0){count=1;value=c&31;}
    else if((c&0xF0)==0xE0){count=2;value=c&15;}
    else if((c&0xF8)==0xF0){count=3;value=c&7;}
    else return '?';
    for(unsigned i=0;i<count;++i){
        const auto part=static_cast<unsigned char>(*p);
        if(!part || (part&0xC0)!=0x80)return '?';
        value=(value<<6)|(part&63);++p;
    }
    return value;
}
}
struct InstallerRenderer::Impl {
    struct Glyph{SDL_Texture* texture=nullptr;int w=0,h=0,x=0,y=0;float advance=0;};
    SDL_Window* window=nullptr;
    SDL_Renderer* renderer=nullptr;
    SDL_Texture* background=nullptr;
    SDL_Texture* logo=nullptr;
    SDL_Texture* re6_logo=nullptr;
    SDL_Texture* re5_logo=nullptr;
    SDL_Texture* graphics_images[3]{};
    SDL_Texture* gyro_image=nullptr;
    SDL_Texture* re5_gyro_image=nullptr;
    SDL_Texture* health_image=nullptr;
    unsigned health_options=~0u;
    SDL_Texture* grenade_image=nullptr;
    unsigned grenade_option=~0u;
    stbtt_fontinfo font{};
    std::map<std::uint64_t,Glyph> glyphs;
    std::vector<std::uint32_t> preview;
    std::string failure;
    bool sdl=false,hidden=false;
    int ascent=0;
    void fill(SDL_Rect rect,SDL_Color c){
        SDL_SetRenderDrawColor(renderer,c.r,c.g,c.b,c.a);SDL_RenderFillRect(renderer,&rect);
    }
    void border(SDL_Rect rect,SDL_Color c){
        SDL_SetRenderDrawColor(renderer,c.r,c.g,c.b,c.a);SDL_RenderDrawRect(renderer,&rect);
    }
    void deadzone_band(int y,float deadzone){
        if(!std::isfinite(deadzone))return;
        const int half=int(std::lround(214.f*std::clamp(deadzone,0.f,0.95f)));
        if(!half)return;
        const SDL_Rect area{350-half,y,2*half+1,9};
        fill(area,{52,26,22,255});
        SDL_RenderSetClipRect(renderer,&area);
        SDL_SetRenderDrawColor(renderer,94,43,34,255);
        for(int x=area.x-8;x<area.x+area.w;x+=6)
            SDL_RenderDrawLine(renderer,x,y+8,x+8,y);
        SDL_RenderSetClipRect(renderer,nullptr);
    }
    void circle(int x,int y,int radius,SDL_Color color){
        SDL_SetRenderDrawColor(renderer,color.r,color.g,color.b,color.a);
        for(int row=-radius;row<=radius;++row){
            const int span=int(std::sqrt(float(radius*radius-row*row)));
            SDL_RenderDrawLine(renderer,x-span,y+row,x+span,y+row);
        }
    }
    void gyro_test(const InstallerModel& m){
        auto*& scene=m.game==GameTarget::RE5?re5_gyro_image:gyro_image;
        const auto* pixels=m.game==GameTarget::RE5?re5::gyro_background::pixels:gyro_background::pixels;
        if(!scene){
            auto* surface=SDL_CreateRGBSurfaceWithFormatFrom(const_cast<std::uint16_t*>(pixels),
                gyro_background::kWidth,gyro_background::kHeight,16,gyro_background::kWidth*2,SDL_PIXELFORMAT_RGB565);
            if(surface){scene=SDL_CreateTextureFromSurface(renderer,surface);SDL_FreeSurface(surface);}
        }
        if(scene)SDL_RenderCopy(renderer,scene,nullptr,nullptr);
        else text(tr(m,"Static frame unavailable","Статичный кадр недоступен"),420,250,24,cream);
        fill({20,20,350,526},{10,12,9,166});border({20,20,350,526},{146,143,121,100});
        fill({20,552,350,152},{10,12,9,184});
        text(tr(m,"GYRO TEST","ТЕСТ ГИРОСКОПА"),36,34,27,cream,318);
        text(tr(m,"Static game frame","Статичный игровой кадр"),390,24,18,cream,750);
        for(unsigned row=0;row<m.item_count();++row){
            const int y=row<7?82+int(row)*52:456;
            if(row==m.selected){
                const bool re5=m.game==GameTarget::RE5;
                fill({28,y,334,row<7?49:42},re5?SDL_Color{50,50,50,180}:SDL_Color{77,31,25,180});
                fill({28,y,3,row<7?49:42},re5?SDL_Color{150,150,150,255}:red);
            }
            if(row==7)text(m.item_label(row),39,y+10,21,cream,312);
            else{
                text(m.item_label(row),39,y+6,18,row==m.selected?cream:muted,218,true,2);
                const auto value=m.item_value(row);
                text(value,351-int(measure(value,18)),y+18,18,cream,90);
            }
        }
        text(m.selected_help(),36,509,14,cream,318,true,2);
        char out[256];
        text(tr(m,"RAW GYRO (rot/s)","ГИРОСКОП RAW (об/с)"),36,560,15,muted,318);
        std::snprintf(out,sizeof(out),"%+.3f  %+.3f  %+.3f",m.diagnostic.gyro_rate[0],m.diagnostic.gyro_rate[1],m.diagnostic.gyro_rate[2]);
        text(out,36,582,19,cream,318);
        std::snprintf(out,sizeof(out),"PREVIEW  X %+.3f  Y %+.3f rad",m.diagnostic.gyro_preview[0],m.diagnostic.gyro_preview[1]);
        text(out,36,614,15,cream,318);
        std::snprintf(out,sizeof(out),"%s  %u  |  %s %u",tr(m,"SENSORS","ДАТЧИКИ"),m.diagnostic.sensors,
                      tr(m,"SAMPLES","ЗАМЕРЫ"),m.diagnostic.samples);
        text(out,36,641,13,muted,318);
        text(!m.diagnostic.connected||!m.diagnostic.sensors?
             tr(m,"No gyro sensor","Нет датчика гироскопа"):m.status_text(),36,663,15,cream,318);
        if(m.diagnostic.calibration_remaining){
            const unsigned left=std::min(200u,m.diagnostic.calibration_remaining);
            fill({36,691,318,4},{35,38,29,255});fill({36,691,int(318*(200-left)/200),4},red);
        }
        text(tr(m,"UP/DOWN: select    LEFT/RIGHT: change    A: confirm",
                  "Вверх/вниз: выбор    Влево/вправо: изменить    A: подтвердить"),390,662,17,cream,850);
        text(tr(m,"X: calibrate    Y: center    B: cancel",
                  "X: калибровать    Y: по центру    B: отменить"),390,688,17,cream,850);
        const auto position=clamp_gyro_preview_position({m.diagnostic.gyro_preview[0],m.diagnostic.gyro_preview[1]});
        const int x=int(std::lround(gyro_preview::origin_x-position.yaw*gyro_preview::pixels_per_radian));
        const int y=int(std::lround(gyro_preview::origin_y-position.pitch*gyro_preview::pixels_per_radian));
        circle(x,y,9,{12,14,11,255});circle(x,y,8,{236,225,192,255});
        circle(x,y,6,{12,14,11,255});circle(x,y,4,{240,56,40,255});
    }
    void health_picture(const InstallerModel& m){
        const unsigned options=unsigned(m.settings.enemy_health_bars)|(unsigned(m.settings.enemy_health_bars&&m.settings.enemy_health_numbers)<<1);
        if(!health_image)health_image=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_STREAMING,health_preview::width,health_preview::height);
        if(!health_image){text(tr(m,"Illustration unavailable","Иллюстрация недоступна"),862,300,18,muted,344);return;}
        if(health_options!=options){
            std::vector<std::uint8_t> pixels(health_preview::width*health_preview::height*4);
            health_preview::draw_rows(m.settings,0,0,[&](int,int y,int w,int,const std::uint8_t* row){
                std::copy(row,row+w*4,pixels.data()+y*health_preview::width*4);
            });
            if(SDL_UpdateTexture(health_image,nullptr,pixels.data(),health_preview::width*4)!=0)return;
            health_options=options;
        }
        const SDL_Rect destination{862,286,344,298};SDL_RenderCopy(renderer,health_image,nullptr,&destination);
        text(tr(m,"Enlarged example","Увеличенный пример"),862,592,14,muted,344);
    }
    void grenade_picture(const InstallerModel& m){
        const unsigned option=unsigned(m.settings.grenade_landing_spot);
        if(!grenade_image)grenade_image=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_STREAMING,grenade_preview::width,grenade_preview::height);
        if(!grenade_image){text(tr(m,"Illustration unavailable","Иллюстрация недоступна"),862,310,18,muted,344);return;}
        if(grenade_option!=option){
            std::vector<std::uint8_t> pixels(grenade_preview::width*grenade_preview::height*4);
            grenade_preview::draw_rows(m.settings,0,0,[&](int,int y,int w,int,const std::uint8_t* row){
                std::copy(row,row+w*4,pixels.data()+y*grenade_preview::width*4);
            });
            if(SDL_UpdateTexture(grenade_image,nullptr,pixels.data(),grenade_preview::width*4)!=0)return;
            grenade_option=option;
        }
        const SDL_Rect destination{862,310,344,230};SDL_RenderCopy(renderer,grenade_image,nullptr,&destination);
        text(tr(m,"Enlarged example","Увеличенный пример"),862,553,14,muted,344);
    }
    void graphics_picture(const InstallerModel& m){
        const unsigned index=m.game==GameTarget::RE6?1:m.game==GameTarget::RE5?2:0;
        const auto image=graphics_preview::image(m.game);
        if(!graphics_images[index]&&graphics_preview::valid_image(image)){
            auto* surface=SDL_CreateRGBSurfaceWithFormatFrom(const_cast<std::uint16_t*>(image.pixels),
                int(image.width),int(image.height),16,int(image.width*2),SDL_PIXELFORMAT_RGB565);
            if(surface){graphics_images[index]=SDL_CreateTextureFromSurface(renderer,surface);SDL_FreeSurface(surface);}
        }
        if(!graphics_images[index]){
            text(tr(m,"Illustration unavailable","Иллюстрация недоступна"),862,360,18,muted,344);return;
        }
        const SDL_Rect destination{862,341,344,194};SDL_RenderCopy(renderer,graphics_images[index],nullptr,&destination);
        const auto topic=graphics_preview::topic_for(m.game,m.selected);
        const auto region=graphics_preview::scaled_focus(m.game,topic,344,194);
        if(region.width&&region.height){
            const SDL_Color gold{245,204,89,255};
            border({862+int(region.x),341+int(region.y),int(region.width),int(region.height)},gold);
            if(region.width>2&&region.height>2)border({863+int(region.x),342+int(region.y),int(region.width)-2,int(region.height)-2},gold);
        }
        text(graphics_preview::caption(topic,m.settings.language==Language::Russian),862,553,17,cream,344,true,2);
        text(tr(m,"Illustration from the game","Иллюстрация из игры"),862,592,14,muted,344);
    }
    Glyph& glyph(std::uint32_t code,unsigned size){
        const auto key=(std::uint64_t(size)<<32)|code;
        const auto found=glyphs.find(key);if(found!=glyphs.end())return found->second;
        Glyph g;
        const float scale=stbtt_ScaleForPixelHeight(&font,float(size));
        int advance=0,left=0;stbtt_GetCodepointHMetrics(&font,int(code),&advance,&left);g.advance=advance*scale;
        auto* bitmap=stbtt_GetCodepointBitmap(&font,scale,scale,int(code),&g.w,&g.h,&g.x,&g.y);
        if(bitmap && g.w>0 && g.h>0){
            std::vector<std::uint32_t> pixels(std::size_t(g.w)*g.h);
            for(std::size_t i=0;i<pixels.size();++i)pixels[i]=0x00FFFFFFu|(std::uint32_t(bitmap[i])<<24);
            g.texture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_STATIC,g.w,g.h);
            if(g.texture){
                SDL_UpdateTexture(g.texture,nullptr,pixels.data(),g.w*4);
                SDL_SetTextureBlendMode(g.texture,SDL_BLENDMODE_BLEND);
            }
        }
        stbtt_FreeBitmap(bitmap,nullptr);
        return glyphs.emplace(key,g).first->second;
    }
    float measure(const std::string& s,unsigned size){
        const char* p=s.c_str();float result=0;
        while(*p && *p!='\n')result+=glyph(next_codepoint(p),size).advance;
        return result;
    }
    void centered_text(const std::string& s,SDL_Rect bounds,unsigned size,SDL_Color c){
        const float baseline=ascent*stbtt_ScaleForPixelHeight(&font,float(size));
        float cursor=0.f;int min_x=width,min_y=height,max_x=-1,max_y=-1;
        const char* p=s.c_str();
        while(*p){
            const auto cp=next_codepoint(p);
            if(cp=='\n')break;
            const auto& g=glyph(cp,size);
            if(g.texture){
                const int left=int(cursor)+g.x,top=int(baseline)+g.y;
                min_x=std::min(min_x,left);min_y=std::min(min_y,top);
                max_x=std::max(max_x,left+g.w);max_y=std::max(max_y,top+g.h);
            }
            cursor+=g.advance;
        }
        if(max_x<=min_x||max_y<=min_y)return;
        const float ink_center_x=(min_x+max_x-1)*.5f;
        const float ink_center_y=(min_y+max_y-1)*.5f;
        const int origin_x=int(std::lround(bounds.x+(bounds.w-1)*.5f-ink_center_x));
        const int origin_y=int(std::lround(bounds.y+(bounds.h-1)*.5f-ink_center_y));
        text(s,origin_x,origin_y,size,c);
    }
    void text(const std::string& s,int x,int y,unsigned size,SDL_Color c,int maximum=0,bool wrap=false,unsigned max_lines=8){
        const float baseline=ascent*stbtt_ScaleForPixelHeight(&font,float(size));
        float cursor=float(x);int row=y;unsigned lines=1;const char* p=s.c_str();
        while(*p){
            const auto cp=next_codepoint(p);
            if(cp=='\n'){if(++lines>max_lines)break;cursor=float(x);row+=int(size)+7;continue;}
            auto& g=glyph(cp,size);
            if(maximum && cursor+g.advance>x+maximum){
                if(!wrap || ++lines>max_lines)break;
                cursor=float(x);row+=int(size)+7;
            }
            if(g.texture){
                SDL_SetTextureColorMod(g.texture,c.r,c.g,c.b);SDL_SetTextureAlphaMod(g.texture,c.a);
                const SDL_Rect dest{int(cursor)+g.x,row+int(baseline)+g.y,g.w,g.h};
                SDL_RenderCopy(renderer,g.texture,nullptr,&dest);
            }
            cursor+=g.advance;
        }
    }
    void curve(const InstallerModel& m){
        const SDL_Rect graph{864,420,336,140};
        fill(graph,{12,14,11,255});border(graph,line);
        SDL_SetRenderDrawColor(renderer,46,49,36,255);
        for(int i=1;i<4;++i){
            SDL_RenderDrawLine(renderer,graph.x+i*graph.w/4,graph.y,graph.x+i*graph.w/4,graph.y+graph.h);
            SDL_RenderDrawLine(renderer,graph.x,graph.y+i*graph.h/4,graph.x+graph.w,graph.y+i*graph.h/4);
        }
        SDL_SetRenderDrawColor(renderer,cream.r,cream.g,cream.b,255);
        for(int i=1;i<=150;++i){
            const float a=(i-1)/150.f,b=i/150.f;
            const int y0=graph.y+graph.h-int(shape_axis(a,0,1,m.settings.stick_curve)*graph.h);
            const int y1=graph.y+graph.h-int(shape_axis(b,0,1,m.settings.stick_curve)*graph.h);
            SDL_RenderDrawLine(renderer,graph.x+(i-1)*graph.w/150,y0,graph.x+i*graph.w/150,y1);
            SDL_RenderDrawLine(renderer,graph.x+(i-1)*graph.w/150,y0+1,graph.x+i*graph.w/150,y1+1);
        }
        if(m.diagnostic.connected){
            const float x=std::fabs(shape_axis(m.diagnostic.raw[0],m.settings.left_deadzone,1));
            const float y=shape_axis(x,0,1,m.settings.stick_curve);
            fill({graph.x+int(x*graph.w)-4,graph.y+graph.h-int(y*graph.h)-4,8,8},red);
        }
        text("0",graph.x-2,graph.y+graph.h+5,14,muted);
        text("1",graph.x+graph.w-8,graph.y+graph.h+5,14,muted);
    }
    void updates(const InstallerModel& m){
        text("GITHUB RELEASES",76,184,17,muted);
        text(kUpdateRepository,78,223,24,cream,690);
        text(std::string(tr(m,"Installed: ","Установлена: "))+kVersion,78,275,21,muted);
        text(std::string(tr(m,"Latest: ","Последняя: "))+(m.update.version.empty()?"—":m.update.version),78,312,21,cream);
        if(m.update.total){
            char progress[80];std::snprintf(progress,sizeof(progress),"%.2f / %.2f MiB",m.update.received/1048576.f,m.update.total/1048576.f);
            text(progress,78,368,18,muted);
            fill({78,407,690,8},{10,12,9,255});
            fill({78,407,int(690*std::min(1.f,float(m.update.received)/m.update.total)),8},red);
        }
        if(!m.update.detail.empty())text(m.update.detail,78,438,15,muted,690);
        for(unsigned i=0;i<m.item_count();++i){
            const int y=458+int(i)*49;
            if(i==m.selected){fill({65,y-2,723,43},highlight);fill({65,y-2,4,43},red);}
            text(m.item_label(i),81,y+7,23,i==m.selected?cream:muted,690);
        }
    }
    void local_update(const InstallerModel& m){
        text(tr(m,"LOCAL UPDATE","ЛОКАЛЬНОЕ ОБНОВЛЕНИЕ"),76,184,17,muted);
        text(tr(m,"Address / port","Адрес / порт"),78,224,18,muted);
        text(m.local_update.address.empty()?"—":m.local_update.address,78,255,25,cream,690);
        text(std::string(tr(m,"State: ","Состояние: "))+m.status_text(),78,303,21,cream,690);
        char progress[96];std::snprintf(progress,sizeof(progress),"%s %u / %u %s",tr(m,"Received:","Получено:"),
            unsigned(m.local_update.received),unsigned(m.local_update.total),tr(m,"bytes","байт"));
        text(progress,78,342,18,muted,690);
        text(tr(m,"Storage: SD card","Хранилище: SD-карта"),78,377,18,muted,690);
        if(!m.local_update.detail.empty())text(m.local_update.detail,78,416,17,cream,690,true,3);
        fill({65,535,723,43},highlight);fill({65,535,4,43},red);
        text(m.item_label(0),81,544,23,cream,690);
    }
    void diagnostics(const InstallerModel& m){
        char out[256];
        text(tr(m,"LIVE INPUT","ПОКАЗАНИЯ КОНТРОЛЛЕРА"),76,184,17,muted);
        text(m.diagnostic.connected?tr(m,"CONTROLLER CONNECTED","КОНТРОЛЛЕР ПОДКЛЮЧЁН")
                                     :tr(m,"NO CONTROLLER","КОНТРОЛЛЕР НЕ ПОДКЛЮЧЁН"),76,223,22,cream);
        std::snprintf(out,sizeof(out),"%s %.2f   |   %s %.2f",tr(m,"LEFT DEADZONE","МЁРТВАЯ ЗОНА ЛЕВОГО"),m.settings.left_deadzone,
                      tr(m,"RIGHT DEADZONE","ПРАВОГО"),m.settings.right_deadzone);
        text(out,78,253,13,muted,690);
        for(unsigned i=0;i<4;++i){
            const int y=273+int(i)*49;
            static const char* axes[]={"LX","LY","RX","RY"};
            text(axes[i],78,y,20,muted);
            fill({136,y+8,428,9},{11,13,10,255});
            deadzone_band(y+8,i<2?m.settings.left_deadzone:m.settings.right_deadzone);
            const float value=std::clamp(m.diagnostic.raw[i],-1.f,1.f);
            const int mid=350,delta=int(value*214);
            fill({value<0?mid+delta:mid,y+8,std::abs(delta),9},cream);
            fill({mid,y+4,1,17},red);
            std::snprintf(out,sizeof(out),"%+.3f  ->  %+.3f",m.diagnostic.raw[i],m.diagnostic.processed[i]);
            text(out,587,y+1,17,cream,190);
        }
        std::snprintf(out,sizeof(out),"GYRO  %+.3f  %+.3f  %+.3f",m.diagnostic.gyro_rate[0],m.diagnostic.gyro_rate[1],m.diagnostic.gyro_rate[2]);
        text(out,78,487,18,cream,690);
        std::snprintf(out,sizeof(out),"PREVIEW  X %+.3f   Y %+.3f",m.diagnostic.gyro_preview[0],m.diagnostic.gyro_preview[1]);
        text(out,78,519,18,cream,690);
        std::snprintf(out,sizeof(out),"STYLE %08X   SENSORS %u   RC %08X   SAMPLES %u",
                      m.diagnostic.style,m.diagnostic.sensors,m.diagnostic.sensor_result,m.diagnostic.samples);
        text(out,78,554,14,muted,690);
        if(m.diagnostic.calibration_remaining){
            fill({78,588,690,6},{10,12,9,255});
            const unsigned left=std::min(200u,m.diagnostic.calibration_remaining);
            fill({78,588,int(690*(200-left)/200),6},red);
        }else if(!m.detail.empty())text(m.detail,78,580,14,muted,690);
    }
};
InstallerRenderer::InstallerRenderer()=default;
InstallerRenderer::~InstallerRenderer(){close();}
bool InstallerRenderer::initialize(const void* data,std::size_t size,const char* logo_path,bool hidden,const char* re6_logo_path,const char* re5_logo_path){
    close();impl_=new Impl;impl_->hidden=hidden;
    if(!data || size<1000){impl_->failure="Shared font unavailable";return false;}
    const auto* bytes=static_cast<const unsigned char*>(data);
    const int offset=stbtt_GetFontOffsetForIndex(bytes,0);
    if(offset<0 || std::size_t(offset)>=size || !stbtt_InitFont(&impl_->font,bytes,offset)){
        impl_->failure="Could not open shared font";return false;
    }
    stbtt_GetFontVMetrics(&impl_->font,&impl_->ascent,nullptr,nullptr);
    SDL_SetMainReady();SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY,"1");
    if(SDL_Init(SDL_INIT_VIDEO)!=0){impl_->failure=SDL_GetError();return false;}
    impl_->sdl=true;
    impl_->window=SDL_CreateWindow("RE4 Controls",SDL_WINDOWPOS_UNDEFINED,SDL_WINDOWPOS_UNDEFINED,width,height,
                                   hidden?SDL_WINDOW_HIDDEN:SDL_WINDOW_SHOWN);
    if(!impl_->window){impl_->failure=SDL_GetError();return false;}
    impl_->renderer=SDL_CreateRenderer(impl_->window,-1,hidden?SDL_RENDERER_SOFTWARE:(SDL_RENDERER_ACCELERATED|SDL_RENDERER_PRESENTVSYNC));
    if(!impl_->renderer)impl_->renderer=SDL_CreateRenderer(impl_->window,-1,SDL_RENDERER_SOFTWARE);
    if(!impl_->renderer){impl_->failure=SDL_GetError();return false;}
    SDL_RenderSetLogicalSize(impl_->renderer,width,height);
    SDL_SetRenderDrawBlendMode(impl_->renderer,SDL_BLENDMODE_BLEND);
    if(logo_path){
        SDL_Surface* surface=SDL_LoadBMP(logo_path);
        if(surface){impl_->logo=SDL_CreateTextureFromSurface(impl_->renderer,surface);SDL_FreeSurface(surface);}
    }
    if(re5_logo_path){
        SDL_Surface* surface=SDL_LoadBMP(re5_logo_path);
        if(surface){impl_->re5_logo=SDL_CreateTextureFromSurface(impl_->renderer,surface);SDL_FreeSurface(surface);}
    }
    if(re6_logo_path){
        SDL_Surface* surface=SDL_LoadBMP(re6_logo_path);
        if(surface){impl_->re6_logo=SDL_CreateTextureFromSurface(impl_->renderer,surface);SDL_FreeSurface(surface);}
    }
    std::vector<std::uint32_t> pixels(width*height);
    for(int y=0;y<height;++y)for(int x=0;x<width;++x){
        const float dx=(x-width*.5f)/(width*.7f),dy=(y-height*.5f)/(height*.8f);
        const unsigned grain=(unsigned(x)*1973u+unsigned(y)*9277u)^unsigned(x*y);
        const int value=9+int(8*(1-std::fmin(1,dx*dx+dy*dy)))+int(grain%3);
        pixels[std::size_t(y)*width+x]=std::uint32_t(value+2)|(std::uint32_t(value+3)<<8)
            |(std::uint32_t(value)<<16)|0xFF000000u;
    }
    impl_->background=SDL_CreateTexture(impl_->renderer,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_STATIC,width,height);
    if(impl_->background)SDL_UpdateTexture(impl_->background,nullptr,pixels.data(),width*4);
    if(hidden)impl_->preview.resize(width*height);
    return true;
}
void InstallerRenderer::draw(const InstallerModel& m){
    if(!impl_ || !impl_->renderer)return;
    auto& p=*impl_;
    const bool re6=m.game==GameTarget::RE6,re5=m.game==GameTarget::RE5;
    const auto accent=re6?purple:re5?gray:red;
    SDL_SetRenderDrawColor(p.renderer,10,12,9,255);SDL_RenderClear(p.renderer);
    if(m.page==InstallerPage::GyroTest){
        p.gyro_test(m);
        if(p.hidden)SDL_RenderReadPixels(p.renderer,nullptr,SDL_PIXELFORMAT_RGBA32,p.preview.data(),width*4);
        SDL_RenderPresent(p.renderer);return;
    }
    if(p.background)SDL_RenderCopy(p.renderer,p.background,nullptr,nullptr);
    auto* logo=re6?p.re6_logo:re5?p.re5_logo:p.logo;
    if(logo){const SDL_Rect dest{42,23,128,128};SDL_RenderCopy(p.renderer,logo,nullptr,&dest);}
    else if(re6)p.text("6",78,36,110,purple);
    else if(re5)p.text("5",78,36,110,gray);
    p.text(re6?"RE6 CONTROLS":re5?"RE5 CONTROLS":"RE4 CONTROLS",183,43,46,cream);
    p.text(m.page_title(),186,106,18,muted);
    if(re5)p.text(m.re5_player==0?tr(m,"PLAYER 1","ИГРОК 1"):tr(m,"PLAYER 2","ИГРОК 2"),690,106,18,gray);
    if(m.recovery_mode)p.text(tr(m,"RECOVERY MODE","\u0420\u0415\u0416\u0418\u041c \u0412\u041e\u0421\u0421\u0422\u0410\u041d\u041e\u0412\u041b\u0415\u041d\u0418\u042f"),620,57,17,cream,480);
    p.text(re4::kVersion,1150,51,18,muted);
    p.text("L",875,106,18,muted);
    constexpr GameTarget games[]{GameTarget::RE4,GameTarget::RE5};
    constexpr SDL_Color colors[]{red,gray};
    constexpr const char* labels[]{"RE4","RE5"};
    for(unsigned tab=0;tab<2;++tab){
        const int x=958+int(tab)*85;const bool active=m.game==games[tab];
        if(active){
            const auto color=colors[tab];
            p.fill({x,100,68,32},{color.r,color.g,color.b,28});
            p.border({x,100,68,32},{color.r,color.g,color.b,80});
            p.fill({x+8,130,52,2},{color.r,color.g,color.b,180});
        }
        p.centered_text(labels[tab],{x,100,68,32},18,active?cream:muted);
    }
    p.text("R",1180,106,18,muted);
    p.fill({52,151,1176,1},line);
    p.fill({52,167,770,449},panel);p.border({52,167,770,449},line);
    p.fill({838,167,390,449},panel);p.border({838,167,390,449},line);
    if(m.page==InstallerPage::Diagnostics)p.diagnostics(m);
    else if(m.page==InstallerPage::Updates)p.updates(m);
    else if(m.page==InstallerPage::LocalUpdate)p.local_update(m);
    else{
        const bool home=m.page==InstallerPage::Home;
        if(!home){
            const auto heading=m.page==InstallerPage::MappingTargets?
                std::string(button_name(m.mapping_source))+tr(m," -> GAME BUTTON"," -> КНОПКА ИГРЫ"):
                tr(m,"SETTINGS","НАСТРОЙКИ");
            p.text(heading,76,184,17,muted);
        }
        const unsigned count=m.item_count(),visible=8;
        unsigned first=m.selected>=visible?m.selected-visible+1:0;
        if(count<visible)first=0;
        for(unsigned i=first;i<count && i<first+visible;++i){
            const int y=(home?185:222)+int(i-first)*49;
            if(i==m.selected){p.fill({65,y-2,743,43},re6?purple_highlight:re5?gray_highlight:highlight);p.fill({65,y-2,4,43},accent);}
            p.text(m.item_label(i),81,y+7,23,i==m.selected?cream:muted,485);
            const auto value=m.item_value(i);
            if(!value.empty())p.text(value,786-int(p.measure(value,18)),y+10,18,cream,240);
        }
        if(count>visible){
            const int track_y=home?186:223;
            p.fill({813,track_y,2,383},{43,45,34,255});
            p.fill({813,track_y+int(m.selected*340/std::max(1u,count-1)),2,43},accent);
        }
    }
    p.text(m.selected_help(),862,185,19,cream,344,true,5);
    if(m.page==InstallerPage::Graphics){
        p.graphics_picture(m);
    }else if(m.page==InstallerPage::LocalUpdate){
        p.text(tr(m,"MANUAL CONNECTION","ПОДКЛЮЧЕНИЕ ВРУЧНУЮ"),862,360,16,muted);
        p.text(tr(m,"Use the shown address from a\ncomputer on the same network.\nReports are downloadable only\nwhile local update is enabled.\nReopen the app after installation.",
                    "Откройте адрес с компьютера\nв той же сети. Отчёты можно\nскачать, пока локальное\nобновление включено. После\nустановки откройте заново."),862,399,19,cream,344,true,6);
    }else if(re6 && m.page!=InstallerPage::Updates){
        p.text(tr(m,"GRAPHICS AND MEASUREMENT","ГРАФИКА И ЖУРНАЛ"),862,360,16,muted);
        p.text(tr(m,"In Uberhand: RE6 Graphics.\nFiltering and anti-aliasing.\nNative gyro is retained.",
                    "В Uberhand: RE6 Graphics.\nФильтрация и сглаживание.\nШтатный гироскоп."),862,399,19,cream,344,true,4);
        if(!m.detail.empty())p.text(m.detail,862,486,16,cream,344,true,4);
    }else if(m.page==InstallerPage::Game){
        if(m.selected<2)p.health_picture(m);
        else if(m.selected==2)p.grenade_picture(m);
    }else if(m.page==InstallerPage::Updates){
        p.text(tr(m,"BEFORE YOU UPDATE","ПЕРЕД ОБНОВЛЕНИЕМ"),862,360,16,muted);
        p.text(tr(m,"Keep Wi-Fi connected.\nReopen the app after installation.\nYour settings are preserved.",
                    "Не отключайте Wi-Fi.\nПосле установки откройте\nприложение заново. Ваши\nнастройки сохраняются."),862,399,19,cream,344,true,6);
        p.text(tr(m,"Wi-Fi connection required","Требуется подключение Wi-Fi"),862,585,15,muted,344);
    }else if(m.page==InstallerPage::ControlGroup && (m.selected_control()==ControlId::Reticle || m.selected_control()==ControlId::ReticleSize)){
        p.text(tr(m,"RETICLE PREVIEW","ОБРАЗЕЦ ПРИЦЕЛА"),862,360,16,muted);
        p.text(tr(m,"Enlarged x2","Увеличено x2"),862,386,18,cream);
        draw_reticle_preview(m.settings,862,412,344,164,[&](int x,int y,int w,int h,unsigned rgb){
            p.fill({x,y,w,h},{Uint8(rgb>>16),Uint8(rgb>>8),Uint8(rgb),Uint8(rgb>>24)});
        });
        p.border({862,412,344,164},line);
        if(m.settings.reticle==ReticleStyle::Off)p.text(tr(m,"Reticle is off","Прицел выключен"),876,433,18,cream,312);
        p.text(tr(m,"Changes with shape and size","Меняется вместе с видом и размером"),862,585,15,muted,344);
    }else if(m.page==InstallerPage::Mapping || m.page==InstallerPage::MappingTargets){
        p.text(tr(m,"PHYSICAL OVERLAY CONTROLS","ФИЗИЧЕСКИЕ КНОПКИ ОВЕРЛЕЯ"),862,386,16,muted,344);
        const auto* mapping_help=re5?tr(m,
            "Overlay buttons stay unchanged.\nOpen it to recover any mapping.\n\nHOME/Capture are system buttons\nand cannot be mapped in RE5.",
            "Кнопки оверлея не меняются.\nОткройте его для исправления\nназначений.\n\nHOME/Capture — системные кнопки\nвне управления RE5."):
            tr(m,"Overlay buttons stay unchanged.\nOpen it to recover any mapping.\n\nHOME/Capture are system buttons\nand cannot be mapped in RE4.",
               "Кнопки оверлея не меняются.\nОткройте его для исправления\nназначений.\n\nHOME/Capture — системные кнопки\nвне управления RE4.");
        p.text(mapping_help,862,420,19,cream,344,true,6);
    }else{
        p.text(tr(m,"STICK RESPONSE","КРИВАЯ СТИКОВ"),862,360,16,muted);
        p.text(curve_name(m.settings.stick_curve,m.settings.language),862,386,18,cream);
        p.curve(m);
        p.text(m.page==InstallerPage::Home?tr(m,"In game: L + R + UP","В игре: L + R + вверх")
                                         :tr(m,"Native stick maximum: 1.00","Максимум скорости стиков: 1.00"),862,585,15,muted,344);
    }
    const bool error=m.page==InstallerPage::LocalUpdate?m.local_update.state==LocalUpdateState::Failed
        :m.page==InstallerPage::Updates?m.update.stage==UpdateStage::Failed
        :m.status==InstallerStatus::Failed||m.status==InstallerStatus::Conflict||m.status==InstallerStatus::GameRunning;
    p.text(m.status_text(),55,632,21,error?red:cream,1170);
    p.fill({52,665,1176,1},line);
    const char* footer=m.page==InstallerPage::Home && !re6
        ?tr(m,"UP/DOWN: select    A: confirm    LEFT/RIGHT: change    ZR: install    -: disable    B: back    +: exit",
              "Вверх/вниз: выбор    A: подтвердить    Влево/вправо: изменить    ZR: установить    -: отключить    B: назад    +: выход")
        :tr(m,"UP/DOWN: select    A: confirm    LEFT/RIGHT: change    B: back    +: exit",
              "Вверх/вниз: выбор    A: подтвердить    Влево/вправо: изменить    B: назад    +: выход");
    p.text(footer,55,682,16,muted,1170);
    if(p.hidden)SDL_RenderReadPixels(p.renderer,nullptr,SDL_PIXELFORMAT_RGBA32,p.preview.data(),width*4);
    SDL_RenderPresent(p.renderer);
}
bool InstallerRenderer::save_preview(const char* path){
    if(!impl_ || impl_->preview.empty() || !path)return false;
    auto* surface=SDL_CreateRGBSurfaceWithFormatFrom(impl_->preview.data(),width,height,32,width*4,SDL_PIXELFORMAT_RGBA32);
    if(!surface)return false;
    const bool ok=SDL_SaveBMP(surface,path)==0;SDL_FreeSurface(surface);return ok;
}
void InstallerRenderer::close(){
    if(!impl_)return;
    for(auto& entry:impl_->glyphs)if(entry.second.texture)SDL_DestroyTexture(entry.second.texture);
    if(impl_->logo)SDL_DestroyTexture(impl_->logo);
    if(impl_->re6_logo)SDL_DestroyTexture(impl_->re6_logo);
    if(impl_->re5_logo)SDL_DestroyTexture(impl_->re5_logo);
    for(auto* texture:impl_->graphics_images)if(texture)SDL_DestroyTexture(texture);
    if(impl_->gyro_image)SDL_DestroyTexture(impl_->gyro_image);
    if(impl_->re5_gyro_image)SDL_DestroyTexture(impl_->re5_gyro_image);
    if(impl_->health_image)SDL_DestroyTexture(impl_->health_image);
    if(impl_->grenade_image)SDL_DestroyTexture(impl_->grenade_image);
    if(impl_->background)SDL_DestroyTexture(impl_->background);
    if(impl_->renderer)SDL_DestroyRenderer(impl_->renderer);
    if(impl_->window)SDL_DestroyWindow(impl_->window);
    if(impl_->sdl)SDL_Quit();
    delete impl_;impl_=nullptr;
}
const char* InstallerRenderer::error()const{return impl_?impl_->failure.c_str():"Not initialized";}
}
