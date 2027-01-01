/* RKEDEMO: an SD BIOS program with independent hardware and rendering modes. */
#include <string.h>
#include "rke.h"
#include "rke_game.h"
#include "world.h"
#define boom rke_demo_explosion_sprite
#include "sprites.h"
#undef boom
#include "demo.h"

#define SCENE_ROWS 24
static union {
    uint8_t video[RKE_PSIZE];
    uint8_t graphics[RKE_GSIZE];
    uint8_t map[RKE_MSIZE];
} work;
static uint8_t sprites[2 * (RKE_SOBJ + 5 * 4)];
static uint8_t stars[16 * 8], hills[16 * 8], pattern[16 * 8];
static uint8_t have_sd;
static uint16_t score;
static uint8_t saved_seq, saved_slot=255;
static const char * const slots[2]={"RKE0.SAV","RKE1.SAV"};

static void text(uint8_t x,uint8_t y,const char *s)
{
    while (*s) rke_put(x++,y,*s++);
}

static void number(uint8_t x,uint8_t y,uint16_t n)
{
    char digits[5];
    uint8_t i=0;
    do { digits[i++]=(char)('0'+n%10); n/=10; } while(n);
    while(i)rke_put(x++,y,digits[--i]);
}

static uint8_t check(const uint8_t *s)
{
    return s[0]^s[1]^s[2]^s[3]^s[4]^s[5]^s[6]^0xA5;
}

static uint8_t load_slot(uint8_t slot,uint8_t *s)
{
    return rke_fload(slots[slot],s,8)==8 && s[0]=='R' && s[1]=='K' &&
        s[2]=='E' && s[3]==1 && s[7]==check(s);
}

static void restore_score(void)
{
    uint8_t a[8],b[8],ok_a,ok_b;
    if(!have_sd)return;
    ok_a=load_slot(0,a);ok_b=load_slot(1,b);
    if(ok_a && (!ok_b || (uint8_t)(a[4]-b[4])<128)){
        saved_slot=0;saved_seq=a[4];score=(uint16_t)a[5] | ((uint16_t)a[6]<<8);
    } else if(ok_b){
        saved_slot=1;saved_seq=b[4];score=(uint16_t)b[5] | ((uint16_t)b[6]<<8);
    }
}

static uint8_t save_score(void)
{
    uint8_t s[8]={'R','K','E',1,(uint8_t)(saved_seq+1),(uint8_t)score,(uint8_t)(score>>8),0};
    uint8_t target=saved_slot==0 ? 1 : 0, size[4];
    if(!have_sd)return 255;
    /* Preserve unrelated files using these names. Keep the other valid
       slot intact through an interrupted write. */
    if(rke_sd_size(slots[target],size)==0 && !load_slot(target,s) && saved_slot==255)return 254;
    s[4]=(uint8_t)(saved_seq+1);s[5]=(uint8_t)score;s[6]=(uint8_t)(score>>8);s[7]=check(s);
    uint8_t status=rke_fsave(slots[target],s,8);
    if(!status){saved_slot=target;saved_seq=s[4];}
    return status;
}

static void video(void)
{
    uint8_t second=0,k,x=1;
    rke_screen(RKE_G64);
    rke_page(work.video);
    rke_cls();
    text(4,3,"PAGE B: DMA SHOWS PROGRAM RAM");
    text(4,7,"SPACE = SWITCH PAGE. AR2 = MENU.");
    rke_page(0);
    text(4,3,"PAGE A: MONITOR SCREEN RAM");
    text(4,7,"SPACE = SWITCH PAGE. AR2 = MENU.");
    for(;;){
        rke_tick(2);k=rke_input();
        if(k&RKE_ESC)break;
        if(k&RKE_A){second^=1;rke_view(second?work.video:0);}
        rke_put(x,10,' ');
        x=(x+1)&63;
        rke_put(x,10,'*');
        text(4,12,"FRAMES:       ");number(12,12,rke_frames);
    }
    rke_page(0);rke_view(0);
}

static void graphics(void)
{
    uint8_t x=10,y=14;
    rke_screen(RKE_G64);
    rke_ginit(work.graphics,RKE_ROMFONT);
    rke_gbox(4,4,120,49);
    rke_gline(6,46,118,8);
    rke_gfill(57,24,13,14);
    rke_gpoint(63,14);
    rke_slist(sprites,2,4,3);
    rke_sput(1,60,28,ball);
    for(;;){
        rke_tick(2);
        if(rke_input()&RKE_ESC)break;
        uint8_t k=rke_held;
        if((k&RKE_LEFT)&&x>5)x--;
        if((k&RKE_RIGHT)&&x<115)x++;
        if((k&RKE_UP)&&y>5)y--;
        if((k&RKE_DOWN)&&y<47)y++;
        rke_sput(0,x,y,ship);
        rke_sdraw();
        rke_gshow();
        text(2,29,"SPRITE COLLISION: ");
        rke_put(20,29,rke_spix(0,1)?'1':'0');
        text(2,30,"ARROWS = POINT STEP, AR2 = MENU");
    }
}

static void hardware_map(void)
{
    uint8_t speed=1, window=0, k;
    rke_screen(RKE_G64);
    rke_mmap(world,world_t);
    rke_mbuf(work.map,RKE_MSIZE);
    rke_mscroll(8,6);
    for(;;){
        rke_tick(2);k=rke_input();
        if(k&RKE_ESC)break;
        if(k&RKE_ENTER){
            window^=1;
            if(window){
                rke_page(0);rke_view(0);rke_cls();
                rke_mwin(0,0,64,30);
                rke_mdraw(rke_mx&0xFE,rke_my&0xFE);
            }else rke_mscroll(rke_mx,rke_my);
        }
        if(k&RKE_B)speed=speed==4?1:speed*2;
        k=rke_held;
        int8_t dx=0,dy=0;
        if((k&RKE_LEFT)&&rke_mx>=speed)dx=-(int8_t)speed;
        if((k&RKE_RIGHT)&&rke_mx+speed<=32)dx=(int8_t)speed;
        if((k&RKE_UP)&&rke_my>=speed)dy=-(int8_t)speed;
        if((k&RKE_DOWN)&&rke_my+speed<=16)dy=(int8_t)speed;
        if(dx||dy){
            if(window)rke_mdraw(rke_mx+2*(dx>0)-2*(dx<0),rke_my+2*(dy>0)-2*(dy<0));
            else rke_mstep(dx,dy);
        }
        text(1,31,window?"WINDOW / ENTER / AR2    ":"DMA / Z SPEED / ENTER / AR2");
    }
    rke_page(0);rke_view(0);
}

static void playfield(void)
{
    RkeCamera camera={0,0,120,48};
    RkeLayer back={stars,16,8,0,0}, front={hills,16,8,0,0};
    uint16_t x=38,y=22,gx=64,gy=34;
    uint8_t status=0;
    rke_seed(rke_frames|1);
    for(uint8_t i=0;i<128;i++){
        stars[i]=rke_rndn(13)==0?1:0;
        hills[i]=(i/16==(i%16+2)/4)?3:0;
    }
    rke_screen(RKE_G64);
    rke_ginit(work.graphics,RKE_ROMFONT);
    rke_slist(sprites,2,4,3);
    for(;;){
        rke_tick(2);
        uint8_t hit=rke_input(),k=rke_held;
        if(hit&RKE_ESC)break;
        if((k&RKE_LEFT)&&x>4)x--;
        if((k&RKE_RIGHT)&&x<238)x++;
        if((k&RKE_UP)&&y>4)y--;
        if((k&RKE_DOWN)&&y<84)y++;
        rke_camera_follow(&camera,x>54?x-54:0,y>22?y-22:0,1);
        back.x=camera.x>>2;back.y=camera.y>>2;
        front.x=camera.x>>1;front.y=camera.y>>1;
        rke_sreset();
        /* Each layer repeats every 16 x 8 cells. Composite one period,
           then copy complete spans instead of shifting each screen cell. */
        rke_layer_draw(pattern,16,16,8,&back,0);
        rke_layer_draw(pattern,16,16,8,&front,1);
        uint8_t *row_dest=rke_gbuf;
        for(uint8_t row=0;row<SCENE_ROWS;row++){
            const uint8_t *span=pattern+(row&7)*16;
            for(uint8_t block=0;block<4;block++){memcpy(row_dest,span,16);row_dest+=16;}
            rke_poll();
        }
        rke_sput(0,(int8_t)(x-camera.x),(int8_t)(y-camera.y),ship);
        if(gx>=camera.x && gx<camera.x+120 && gy>=camera.y && gy<camera.y+43)
            rke_sput(1,(int8_t)(gx-camera.x),(int8_t)(gy-camera.y),ball);
        else rke_sput(1,0,0,0);
        rke_sdraw();
        if(rke_spix(0,1)){
            score++;
            gx=8+rke_rndn(216);gy=4+rke_rndn(80);
            rke_sfx(coin);
        }
        if(hit&RKE_ENTER)status=save_score();
        rke_gall();rke_gshow();
        text(0,26,"PARALLAX 1/4 + 1/2   SCORE:      ");number(27,26,score);
        text(0,28,"ARROWS: MOVE   ENTER: SAVE   AR2: MENU");
        text(0,29,"CAM X:       Y:        SAVE:     ");
        number(7,29,camera.x);number(16,29,camera.y);number(29,29,status);
    }
}

static void sound(void)
{
    uint8_t k,show=0;
    rke_screen(RKE_G64);
    text(3,3,"EI / DI / INTE   FRAME-CALIBRATED AUDIO");
    text(3,5,"SPACE, Z: EFFECTS. ENTER: START/STOP TUNE.");
    text(3,7,"AR2: MENU.");
    for(;;){
        if(show)rke_mus();else rke_tick(1);
        k=rke_input();
        if(k&RKE_ESC)break;
        if(k&RKE_A)rke_sfx(laser);
        if(k&RKE_B)rke_sfx(boom);
        if(k&RKE_ENTER){show^=1;rke_play(show?demo:0);}
        text(3,10,show?"MUSIC ON ":"MUSIC OFF");
    }
    rke_play(0);
}

static void disk(void)
{
    uint8_t entries[6*RKE_SD_DIR_SIZE], status=0, size[4];
    uint16_t n=0;
    for(;;){
        rke_screen(RKE_G64);
        text(3,3,"SD BIOS / DIRECTORY / FILE SIZE / SAVE");
        text(3,5,"SD MODE: ");rke_put(12,5,have_sd?'2':'-');
        if(have_sd){
            n=rke_sd_list("",entries,6);
            text(3,7,"DIRECTORY: ");
            if(n<=6){
                number(15,7,n);
                for(uint8_t i=0;i<n;i++){
                    const uint8_t *e=entries+i*RKE_SD_DIR_SIZE;
                    for(uint8_t j=0;j<11;j++)rke_put(3+j+(j>=8),10+i,e[j]);
                    rke_put(11,10+i,'.');
                }
            }else text(15,7,"DIRECTORY ERROR");
            text(3,17,"CURRENT SCORE: ");number(18,17,score);
            text(3,19,"SAVE STATUS: ");number(16,19,status);
            if(saved_slot<2 && rke_sd_size(slots[saved_slot],size)==0){
                text(3,21,"SLOT SIZE: ");number(14,21,(uint16_t)size[0]|((uint16_t)size[1]<<8));
            }
        }
        text(3,24,"ENTER: SAVE SCORE   AR2: MENU");
        for(;;){
            rke_tick(2);
            uint8_t k=rke_input();
            if(k&RKE_ESC)return;
            if(k&RKE_ENTER){status=save_score();break;}
        }
    }
}

int main(void)
{
    static const char * const choices[]={
        "VIDEO / DMA PAGES","POINT / GFX / SPRITES","MAP / DMA SCROLL",
        "PLAYFIELD / PARALLAX / SAVE","SOUND / EI-DI","SD BIOS / FILES"
    };
    static void (*const modes[])(void)={video,graphics,hardware_map,playfield,sound,disk};
    uint8_t selected=0,k;
    have_sd=rke_finit()==2;
    restore_score();
    for(;;){
        rke_screen(RKE_G64);
        text(3,3,"RK ENGINE 1.0 / RADIO-86RK / SD BIOS");
        text(3,5,"MAKSIM PASHKEVICH");
        for(uint8_t i=0;i<6;i++){
            rke_put(3,8+i*2,i==selected?'>':' ');
            text(5,8+i*2,choices[i]);
        }
        text(3,23,"UP/DOWN: SELECT   ENTER: RUN   AR2: EXIT");
        for(;;){
            rke_tick(2);k=rke_input();
            if(k)break;
        }
        if(k&RKE_ESC)break;
        if(k&RKE_UP)selected=selected?selected-1:5;
        if(k&RKE_DOWN)selected=selected==5?0:selected+1;
        if(k&(RKE_ENTER|RKE_A))modes[selected]();
    }
    rke_done();
    while(rke_anykey())rke_poll();
    rke_fexit();
    return 0;
}
