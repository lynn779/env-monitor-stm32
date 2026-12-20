#include "env_logic.h"
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
static unsigned checks;
#define CHECK(expr) do { ++checks; if (!(expr)) {fprintf(stderr,"line %d: %s\n",__LINE__,#expr);exit(1);} } while(0)
static void sensors(void)
{
    uint8_t example[] = {0xbe,0xef};
    CHECK(env_crc8(example,2)==0x92);
    uint8_t frame[] = {0x66,0x66,0x93,0x80,0x00,0xa2};
    EnvReading r = {0,0};
    CHECK(env_decode_sht3x(frame,&r));
    CHECK(r.temp10==250 && r.rh10==500);
    for(unsigned i=0;i<48;++i) {
        frame[i/8] ^= (uint8_t)(1u<<(i%8));
        r.temp10=-10; r.rh10=1;
        CHECK(!env_decode_sht3x(frame,&r));
        CHECK(r.temp10==-10 && r.rh10==1);
        frame[i/8] ^= (uint8_t)(1u<<(i%8));
    }
    uint8_t bounds[] = {0,0,0x81,0xff,0xff,0xac};
    CHECK(env_decode_sht3x(bounds,&r));
    CHECK(r.temp10==-450 && r.rh10==1000);
}
static void manual(void)
{
    EnvControl c;
    env_init(&c,30);
    CHECK(env_output(&c,0)==0);
    env_turn(&c,1); CHECK(env_output(&c,0)==30);
    env_turn(&c,3); CHECK(env_output(&c,0)==45);
    env_turn(&c,INT32_MAX); CHECK(env_output(&c,0)==100);
    env_turn(&c,-1); CHECK(env_output(&c,0)==95);
    env_turn(&c,INT32_MIN); CHECK(env_output(&c,0)==0);
    env_init(&c,33);
    env_turn(&c,15); CHECK(env_output(&c,0)==100);
    env_turn(&c,-1); CHECK(env_output(&c,0)==98);
    env_mode(&c,true);
    env_turn(&c,-1); CHECK(c.threshold10==275);
    env_turn(&c,INT32_MAX); CHECK(c.threshold10==400);
    env_turn(&c,INT32_MIN); CHECK(c.threshold10==150);
    env_mode(&c,false); CHECK(env_output(&c,0)==0);
}
static void automatic(void)
{
    EnvControl c;
    env_init(&c,30); env_mode(&c,true);
    CHECK(env_output(&c,0)==0);
    env_observe(&c,true,350,0); CHECK(env_output(&c,0)==0);
    int16_t temps[]={279,280,279,270,300,299,290,320,319,310,260,350};
    uint8_t expected[]={0,30,30,0,60,60,30,100,100,60,0,100};
    for(unsigned i=0;i<sizeof(expected);++i) {
        uint32_t now = (i+1u)*1000u;
        env_observe(&c,true,temps[i],now);
        CHECK(env_output(&c,now)==expected[i]);
    }
    env_observe(&c,false,0,13000);
    CHECK(env_output(&c,14999)==100);
    CHECK(env_output(&c,15000)==0 && !c.ready);
    env_observe(&c,true,350,16000);
    CHECK(env_output(&c,16000)==0);
    env_observe(&c,false,0,17000);
    env_observe(&c,true,350,18000);
    CHECK(env_output(&c,18000)==0);
    env_observe(&c,true,350,19000);
    CHECK(env_output(&c,19000)==100);
    env_mode(&c,false); CHECK(env_output(&c,19001)==0);
    env_turn(&c,1); CHECK(env_output(&c,23000)==30 && !c.ready);
    env_init(&c,30); env_mode(&c,true);
    env_observe(&c,true,350,UINT32_MAX-1500u);
    env_observe(&c,true,350,UINT32_MAX-500u);
    CHECK(env_output(&c,2498u)==100);
    CHECK(env_output(&c,2499u)==0);
}
static void light(void)
{
    uint16_t lx=0;
    uint8_t raw[2]={0,0};
    CHECK(env_bh1750_lux(raw,&lx) && lx==0);
    raw[1]=120; CHECK(env_bh1750_lux(raw,&lx) && lx==100);
    raw[0]=0x04; raw[1]=0xb0; CHECK(env_bh1750_lux(raw,&lx) && lx==1000);
    raw[0]=255; raw[1]=254; CHECK(env_bh1750_lux(raw,&lx) && lx==54612);
    raw[1]=255; CHECK(!env_bh1750_lux(raw,&lx) && lx==54612);
    CHECK(!env_bh1750_lux(NULL,&lx));
    CHECK(!env_bh1750_lux(raw,NULL));
}
int main(void)
{
    sensors(); manual(); automatic(); light();
    printf("PASS: %u checks\n",checks);
    return 0;
}
