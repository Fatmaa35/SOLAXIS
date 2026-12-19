/*
 *  GUNEBAKAN - AKILLI GUNES TAKIP SISTEMI 
 * Senaryo:
 *   - Panelin dort kosesinde birer isik sensoru (LDR) vardir:
 *       IN0 = sol ust, IN1 = sag ust, IN2 = sol alt, IN3 = sag alt
 *   - Sol taraf sag taraftan daha aydinliksa panel sola (doguya),
 *     sag taraf daha aydinliksa saga (batiya) doner.  -> yatay servo
 *   - Ust taraf daha aydinliksa panel yukari, alt taraf daha
 *     aydinliksa asagi egilir.                           -> dikey servo
 *   - Fark kucukse (olu bolge) servo kipirdamaz: titreme olmaz.
 *   - Hava kararinca (gece) panel yavasca dogu yonune, sabah
 *     gunesinin dogacagi konuma doner ve orada bekler.
 *   - LCD'de acilar, isik farklari ve calisma modu gorunur.
 * Kristal: 12 MHz  (1 makine cevrimi = 1 timer sayimi = 1 us)
 */

#include <reg51.h>

#define ADC_VERI  P1
#define LCD_VERI  P0

sbit ADD_A     = P3^0;
sbit ADD_B     = P3^1;
sbit EOC       = P3^2;
sbit ALE_START = P3^3;
sbit OE        = P3^4;
sbit LCD_RS    = P3^5;
sbit LCD_E     = P3^6;
sbit SERVO_Y   = P2^0;      
sbit SERVO_D   = P2^1;      

#define OLU_BOLGE      12   
#define GECE_ESIGI     80   

#define YATAY_MIN      0    
#define YATAY_MAX      180
#define DIKEY_MIN      0    
#define DIKEY_MAX      9

#define GECE_YATAY     0   
#define GECE_DIKEY     20

#define ADIM_CERCEVE   2    

volatile unsigned int darbe_y = 1500;   
volatile unsigned int darbe_d = 1500;   
volatile unsigned char cerceve = 0;  

unsigned char aci_y = 90;
unsigned char aci_d = 45;
unsigned char gece = 0;
int hata_y = 0, hata_d = 0;


void timer0_isr(void) interrupt 1
{
    static unsigned char faz = 0;
    static unsigned int ty, td;    
    unsigned int yukle;

    if (faz == 0)
    {
        ty = darbe_y;              
        td = darbe_d;
        SERVO_Y = 1;
        yukle = 65536 - ty;
        faz = 1;
    }
    else if (faz == 1)
    {
        SERVO_Y = 0;
        SERVO_D = 1;
        yukle = 65536 - td;
        faz = 2;
    }
    else
    {
        SERVO_D = 0;
        yukle = 65536 - (20000 - ty - td);
        faz = 0;
        cerceve = 1;               
    }
    TH0 = yukle >> 8;
    TL0 = yukle & 0xFF;
}


unsigned int aci_to_us(unsigned char aci)
{
    return 1000 + (unsigned int)aci * 50 / 9;
}

void servolari_guncelle(void)
{
    unsigned int y = aci_to_us(aci_y);
    unsigned int d = aci_to_us(aci_d);
    EA = 0;                         
    darbe_y = y;
    darbe_d = d;
    EA = 1;
}


void bekle_kisa(void)               
{
    unsigned char i = 30;
    while (--i);
}

void bekle_ms(unsigned int ms)      
{
    unsigned int i, j;
    for (i = 0; i < ms; i++)
        for (j = 0; j < 120; j++);
}




unsigned char adc_oku(unsigned char kanal)
{
    unsigned int t;
    unsigned char deger;

    ADD_A = kanal & 1;
    ADD_B = (kanal >> 1) & 1;

    ALE_START = 1;                 
    ALE_START = 0;                  

    t = 0;
    while (EOC == 1 && ++t < 1000);     
    t = 0;
    while (EOC == 0 && ++t < 60000);    
    if (t >= 60000)
        return 0;

    OE = 1;                         
    deger = ADC_VERI;
    OE = 0;
    return deger;
}


void lcd_yaz(unsigned char d, unsigned char rs)
{
    LCD_RS = rs;
    LCD_VERI = d;
    LCD_E = 1;
    LCD_E = 0;
    bekle_kisa();
}

#define lcd_komut(k) lcd_yaz((k), 0)
#define lcd_veri(v)  lcd_yaz((v), 1)

void lcd_yazi(char *s)
{
    while (*s)
        lcd_veri(*s++);
}

void lcd_sayi3(unsigned char n)
{
    lcd_veri(n / 100 + '0');
    lcd_veri((n / 10) % 10 + '0');
    lcd_veri(n % 10 + '0');
}

void lcd_isaretli(int n)
{
    if (n > 99) n = 99;
    if (n < -99) n = -99;
    if (n < 0) { lcd_veri('-'); n = -n; }
    else       { lcd_veri('+'); }
    lcd_veri(n / 10 + '0');
    lcd_veri(n % 10 + '0');
}

void lcd_baslat(void)
{
    bekle_ms(20);
    lcd_komut(0x38);
    lcd_komut(0x0C);
    lcd_komut(0x06);
    lcd_komut(0x01);
    bekle_ms(2);
}

void ekran_guncelle(void)
{
    lcd_komut(0x80);
    lcd_yazi("Y:");  lcd_sayi3(aci_y);
    lcd_yazi(" D:"); lcd_sayi3(aci_d);
    lcd_yazi(gece ? " GECE" : " GUN ");

    lcd_komut(0xC0);
    lcd_yazi("dY:"); lcd_isaretli(hata_y);
    lcd_yazi(" dD:"); lcd_isaretli(hata_d);
    lcd_yazi("   ");
}



unsigned char yaklas(unsigned char deger, unsigned char hedef)
{
    if (deger < hedef) return deger + 1;
    if (deger > hedef) return deger - 1;
    return deger;
}

void takip_adimi(void)
{
    unsigned char sol_ust, sag_ust, sol_alt, sag_alt;
    unsigned int toplam;

    sol_ust = adc_oku(0);
    sag_ust = adc_oku(1);
    sol_alt = adc_oku(2);
    sag_alt = adc_oku(3);

    
    hata_y = ((int)sol_ust + sol_alt) - ((int)sag_ust + sag_alt);
    hata_d = ((int)sol_ust + sag_ust) - ((int)sol_alt + sag_alt);
    toplam = (unsigned int)sol_ust + sag_ust + sol_alt + sag_alt;

    if (toplam < GECE_ESIGI)
    {
        
        gece = 1;
        aci_y = yaklas(aci_y, GECE_YATAY);
        aci_d = yaklas(aci_d, GECE_DIKEY);
        return;
    }
    gece = 0;

    if (hata_y > OLU_BOLGE && aci_y > YATAY_MIN)
        aci_y--;                        
    else if (hata_y < -OLU_BOLGE && aci_y < YATAY_MAX)
        aci_y++;                        

    if (hata_d > OLU_BOLGE && aci_d < DIKEY_MAX)
        aci_d++;                        
    else if (hata_d < -OLU_BOLGE && aci_d > DIKEY_MIN)
        aci_d--;                       
}

 /*  ANA PROGRAM*/
void main(void)
{
    unsigned char sayac = 0;

    SERVO_Y = 0;
    SERVO_D = 0;
    OE = 0;
    ALE_START = 0;
    ADC_VERI = 0xFF;                

    TMOD = 0x01;                    
    TH0 = 0xFF; TL0 = 0xFF;        
    ET0 = 1;
    EA  = 1;
    TR0 = 1;

    lcd_baslat();
    lcd_yazi("   GUNEBAKAN");
    lcd_komut(0xC0);
    lcd_yazi(" Gunes Takipci");
    bekle_ms(1500);

    while (1)
    {
        if (!cerceve)
            continue;           
        cerceve = 0;
        sayac++;

        if (sayac % ADIM_CERCEVE == 0)
        {
            takip_adimi();
            servolari_guncelle();
        }

        if (sayac >= 10)    
        {
            sayac = 0;
            ekran_guncelle();
        }
    }
}