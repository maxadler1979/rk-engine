/* An isolated SD diagnostic. Reserved names are relative to this .RK. */
#include "rke.h"
#include "rke_game.h"

static RkePager pager;
static uint8_t data[600], entries[RKE_SD_DIR_SIZE*12], size[4];
static const char from[]="RKECHK.TMP", to[]="RKECHK.DAT";
static uint8_t owned_from,owned_to,line=5,failed;
static void print(uint8_t x,uint8_t y,const char *s){while(*s)rke_put(x++,y,*s++);}
static void report(const char *label,uint8_t good)
{
    print(2,line,good?"OK ":"FAIL ");
    print(8,line++,label);
    if(!good)failed=1;
}

int main(void)
{
    uint8_t sd=rke_finit();
    rke_screen(RKE_TXT);
    print(2,2,"RK ENGINE / SD BIOS TEST");
    report("SD BIOS FOUND",sd==2);
    if(sd==2){
        if(rke_sd_size(from,size)==0||rke_sd_size(to,size)==0){
            print(2,line++,"TEST FILE EXISTS. USE AN EMPTY FOLDER.");
            failed=1;
        }else{
            for(uint16_t i=0;i<600;i++)data[i]=(uint8_t)(i^(i>>8));
            owned_from=1;
            report("SAVE 600 BYTES",rke_fsave(from,data,600)==0);
            if(!failed){
                report("32-BIT SIZE",rke_sd_size(from,size)==0 && size[0]==88 && size[1]==2 && !size[2] && !size[3]);
                uint16_t n=rke_sd_list("",entries,12);
                uint8_t listed=0;
                if(n<=12)for(uint8_t i=0;i<n;i++){
                    const uint8_t *e=entries+i*RKE_SD_DIR_SIZE;
                    if(e[0]=='R' && e[1]=='K' && e[2]=='E' && e[3]=='C' && e[8]=='T' && e[12]==88 && e[13]==2)listed=1;
                }
                report("DIRECTORY RECORD",listed);
                rke_pager_open(&pager,from);
                report("READ BOTH SIDES OF 512",rke_pager_byte(&pager,511)==254 && rke_pager_byte(&pager,512)==2);
                report("END OF FILE",rke_pager_byte(&pager,600)==RKE_PAGER_EOF);
                if(rke_sd_move(from,to)==0){owned_from=0;owned_to=1;}
                report("RENAME WITHIN FOLDER",owned_to);
                if(owned_to)report("VERIFY RENAMED FILE",rke_fload(to,data,600)==600 && data[599]==85);
            }
            if(owned_from)rke_fdel(from);
            if(owned_to)report("DELETE TEST FILE",rke_fdel(to)==0);
        }
    }
    print(2,line+1,failed?"RESULT: FAIL":"RESULT: OK");
    print(2,line+3,"PRESS A KEY TO EXIT");
    rke_waitkey();rke_done();rke_fexit();
    return 0;
}
