// Made by tools/sh7604gen.py from ares's SH7604 (component/processor/sh2/sh7604); edit that, not this.
	struct INTC {
		struct ICR {
			u8 vecmd;
			u8 nmie;
			u8 nmil;
		} icr;
		struct IPRA {
			u8 wdtip;
			u8 dmacip;
			u8 divuip;
		} ipra;
		struct IPRB {
			u8 frtip;
			u8 sciip;
		} iprb;
		struct VCRA {
			u8 srxv;
			u8 serv;
		} vcra;
		struct VCRB {
			u8 stev;
			u8 stxv;
		} vcrb;
		struct VCRC {
			u8 focv;
			u8 ficv;
		} vcrc;
		struct VCRD {
			u8 fovv;
		} vcrd;
		struct VCRWDT {
			u8 bcmv;
			u8 witv;
		} vcrwdt;
	} intc;
	struct DMAC {
		u32 sar[2];
		u32 dar[2];
		u32 tcr[2];
		struct CHCR {
			u8 de;
			u8 te;
			u8 ie;
			u8 ta;
			u8 tb;
			u8 dl;
			u8 ds;
			u8 al;
			u8 am;
			u8 ar;
			u8 ts;
			u8 sm;
			u8 dm;
		} chcr[2];
		u8	vcrdma[2];
		u8	drcr[2];
		struct DMAOR {
			u8 dme;
			u8 nmif;
			u8 ae;
			u8 pr;
		} dmaor;
		u8 dreq[2];
		u8 pendingIRQ;
	} dmac;
	struct SCI {
		struct SMR {
			u8 cks;
			u8 mp;
			u8 stop;
			u8 oe;
			u8 pe;
			u8 chr;
			u8 ca;
		} smr;
		struct SCR {
			u8 cke;
			u8 teie;
			u8 mpie;
			u8 re;
			u8 te;
			u8 rie;
			u8 tie;
		} scr;
		struct SSR {
			u8 mpbt;
			u8 mpb;
			u8 tend;
			u8 per;
			u8 fer;
			u8 orer;
			u8 rdrf;
			u8 tdre;
		} ssr;
		u8 brr;
		u8 tdr;
		u8 rdr;
		u8 pendingTransmitEmptyIRQ;
		u8 pendingReceiveFullIRQ;
	} sci;
	struct WDT {
		struct WTCSR {
			u8 cks;
			u8 tme;
			u8 wtit;
			u8 ovf;
		} wtcsr;
		struct RSTCSR {
			u8 rsts;
			u8 rste;
			u8 wovf;
		} rstcsr;
		u8 wtcnt;
		u32 counter;
		u8 pendingIRQ;
		u8 select;
	} wdt;
	struct UBC {
		u32 bara;
		u32 bamra;
		struct BBRA {
			u8 sza;
			u8 rwa;
			u8 ida;
			u8 cpa;
		} bbra;
		u32 barb;
		u32 bamrb;
		struct BBRB {
			u8 szb;
			u8 rwb;
			u8 idb;
			u8 cpb;
		} bbrb;
		u32 bdrb;
		u32 bdmrb;
		struct BRCR {
			u8 pcbb;
			u8 dbeb;
			u8 seq;
			u8 cmfpb;
			u8 cmfcb;
			u8 pcba;
			u8 umd;
			u8 ebbe;
			u8 cmfpa;
			u8 cmfca;
		} brcr;
	} ubc;
	struct FRT {
		struct TIER {
			u8 ovie;
			u8 ociae;
			u8 ocibe;
			u8 icie;
		} tier;
		struct FTCSR {
			u8 cclra;
			u8 ovf;
			u8 ocfa;
			u8 ocfb;
			u8 icf;
		} ftcsr;
		u16 frc;
		u16 ocra;
		u16 ocrb;
		struct TCR {
			u8 cks;
			u8 iedg;
		} tcr;
		struct TOCR {
			u8 olvla;
			u8 olvlb;
			u8 ocrs;
		} tocr;
		u16 ficr;
		u32 counter;
		u8	pendingOutputIRQ;
	} frt;
	struct BSC {
		struct BCR1 {
			u8 dram;
			u8 a0lw;
			u8 a1lw;
			u8 ahlw;
			u8 pshr;
			u8 bstrom;
			u8 a2endian;
			u8 master;
		} bcr1;
		struct BCR2 {
			u8 a1sz;
			u8 a2sz;
			u8 a3sz;
		} bcr2;
		struct WCR {
			u8 w0;
			u8 w1;
			u8 w2;
			u8 w3;
			u8 iw0;
			u8 iw1;
			u8 iw2;
			u8 iw3;
		} wcr;
		struct MCR {
			u8 rcd;
			u8 trp;
			u8 rmode;
			u8 rfsh;
			u8 amx;
			u8 sz;
			u8 trwl;
			u8 rasd;
			u8 be;
			u8 tras;
		} mcr;
		struct RTCSR {
			u8 cks;
			u8 cmie;
			u8 cmf;
		} rtcsr;
		u8 rtcnt;
		u8 rtcor;
	} bsc;
	struct SBYCR {
		u8 sci;
		u8 frt;
		u8 divu;
		u8 mult;
		u8 dmac;
		u8 hiz;
		u8 sby;
	} sbycr;
	struct DIVU {
		u32 dvsr;
		struct DVCR {
			u8 ovf;
			u8 ovfie;
		} dvcr;
		u8 vcrdiv;
		u32 dvdnth;
		u32 dvdntl;
	} divu;
