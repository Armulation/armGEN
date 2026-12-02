// Made by tools/sh7604gen.py from ares's SH7604 (component/processor/sh2/sh7604); edit that, not this.
static u8 shInternalReadByte(struct SH2* S, u32 address, u8 data) {
  switch(address) {

  //SMR: serial mode register
  case 0xfffffe00:
    IO_SET(data, 0, 1, S->sci.smr.cks);
    IO_SET(data, 2, 2, S->sci.smr.mp);
    IO_SET(data, 3, 3, S->sci.smr.stop);
    IO_SET(data, 4, 4, S->sci.smr.oe);
    IO_SET(data, 5, 5, S->sci.smr.pe);
    IO_SET(data, 6, 6, S->sci.smr.chr);
    IO_SET(data, 7, 7, S->sci.smr.ca);
    return data;

  //BRR: bit rate register
  case 0xfffffe01:
    IO_SET(data, 0, 7, S->sci.brr);
    return data;

  //SCR: serial control register
  case 0xfffffe02:
    IO_SET(data, 0, 1, S->sci.scr.cke);
    IO_SET(data, 2, 2, S->sci.scr.teie);
    IO_SET(data, 3, 3, S->sci.scr.mpie);
    IO_SET(data, 4, 4, S->sci.scr.re);
    IO_SET(data, 5, 5, S->sci.scr.te);
    IO_SET(data, 6, 6, S->sci.scr.rie);
    IO_SET(data, 7, 7, S->sci.scr.tie);
    return data;

  //TDR: transmit data register
  case 0xfffffe03:
    IO_SET(data, 0, 7, S->sci.tdr);
    return data;

  //SSR: serial status register
  case 0xfffffe04:
    IO_SET(data, 0, 0, S->sci.ssr.mpbt);
    IO_SET(data, 1, 1, S->sci.ssr.mpb);
    IO_SET(data, 2, 2, S->sci.ssr.tend);
    IO_SET(data, 3, 3, S->sci.ssr.per);
    IO_SET(data, 4, 4, S->sci.ssr.fer);
    IO_SET(data, 5, 5, S->sci.ssr.orer);
    IO_SET(data, 6, 6, S->sci.ssr.rdrf);
    IO_SET(data, 7, 7, S->sci.ssr.tdre);
    return data;

  //RDR: receive data register
  case 0xfffffe05:
    IO_SET(data, 0, 7, S->sci.rdr);
    return data;

  //TIER: timer interrupt enable register
  case 0xfffffe10:
    IO_SET(data, 0, 0, 1);
    IO_SET(data, 1, 1, S->frt.tier.ovie);
    IO_SET(data, 2, 2, S->frt.tier.ocibe);
    IO_SET(data, 3, 3, S->frt.tier.ociae);
    IO_SET(data, 7, 7, S->frt.tier.icie);
    return data;

  //FTCSR: free-running timer control/status register
  case 0xfffffe11:
    IO_SET(data, 0, 0, S->frt.ftcsr.cclra);
    IO_SET(data, 1, 1, S->frt.ftcsr.ovf);
    IO_SET(data, 2, 2, S->frt.ftcsr.ocfb);
    IO_SET(data, 3, 3, S->frt.ftcsr.ocfa);
    IO_SET(data, 7, 7, S->frt.ftcsr.icf);
    return data;

  //FRC: free-running counter
  case 0xfffffe12: return ((u8) (S->frt.frc >> 1 * 8));
  case 0xfffffe13: return ((u8) (S->frt.frc >> 0 * 8));

  //OCRA/OCRB: output compare registers A and B
  case 0xfffffe14: return S->frt.tocr.ocrs == 0 ? ((u8) (S->frt.ocra >> 1 * 8)) : ((u8) (S->frt.ocrb >> 1 * 8));
  case 0xfffffe15: return S->frt.tocr.ocrs == 0 ? ((u8) (S->frt.ocra >> 0 * 8)) : ((u8) (S->frt.ocrb >> 0 * 8));

  //TCR: timer control register
  case 0xfffffe16:
    IO_SET(data, 0, 0, BIT(S->frt.tcr.cks, 0));
    IO_SET(data, 1, 1, BIT(S->frt.tcr.cks, 1));
    IO_SET(data, 7, 7, S->frt.tcr.iedg);
    return data;

  //TOCR: timer output compare control register
  case 0xfffffe17:
    IO_SET(data, 0, 0, S->frt.tocr.olvlb);
    IO_SET(data, 1, 1, S->frt.tocr.olvla);
    IO_SET(data, 4, 4, S->frt.tocr.ocrs);
    IO_SET(data, 5, 5, 1);
    IO_SET(data, 6, 6, 1);
    IO_SET(data, 7, 7, 1);
    return data;

  //FICR: input capture register
  case 0xfffffe18: return ((u8) (S->frt.ficr >> 1 * 8));
  case 0xfffffe19: return ((u8) (S->frt.ficr >> 0 * 8));

  //IPRB: interrupt priority level setting register B
  case 0xfffffe60:
    IO_SET(data, 0, 3, S->intc.iprb.frtip);
    IO_SET(data, 4, 7, S->intc.iprb.sciip);
    return data;
  case 0xfffffe61: return data;

  //VCRA: vector number setting register A
  case 0xfffffe62:
    IO_SET(data, 0, 6, S->intc.vcra.serv);
    return data;
  case 0xfffffe63:
    IO_SET(data, 0, 6, S->intc.vcra.srxv);
    return data;

  //VCRB: vector number setting register B
  case 0xfffffe64:
    IO_SET(data, 0, 6, S->intc.vcrb.stxv);
    return data;
  case 0xfffffe65:
    IO_SET(data, 0, 6, S->intc.vcrb.stev);
    return data;

  //VCRC: vector number setting register C
  case 0xfffffe66:
    IO_SET(data, 0, 6, S->intc.vcrc.ficv);
    return data;
  case 0xfffffe67:
    IO_SET(data, 0, 6, S->intc.vcrc.focv);
    return data;

  //VCRD: vector number setting register D
  case 0xfffffe68:
    IO_SET(data, 0, 6, S->intc.vcrd.fovv);
    return data;
  case 0xfffffe69: return data;

  //DRCR0: DMA request/response selection control register 0
  case 0xfffffe71:
    IO_SET(data, 0, 1, S->dmac.drcr[0]);
    return data;

  //DRCR1: DMA request/response selection control register 1
  case 0xfffffe72:
    IO_SET(data, 0, 1, S->dmac.drcr[1]);
    return data;

  //WTCSR: watchdog timer control/status register
  case 0xfffffe80:
    IO_SET(data, 0, 2, S->wdt.wtcsr.cks);
    IO_SET(data, 5, 5, S->wdt.wtcsr.tme);
    IO_SET(data, 6, 6, S->wdt.wtcsr.wtit);
    IO_SET(data, 7, 7, S->wdt.wtcsr.ovf);
    return data;

  //WTCNT: watchdog timer counter
  case 0xfffffe81:
    IO_SET(data, 0, 7, S->wdt.wtcnt);
    return data;

  //RSTCSR: reset control/status register
  case 0xfffffe83:
    IO_SET(data, 5, 5, S->wdt.rstcsr.rsts);
    IO_SET(data, 6, 6, S->wdt.rstcsr.rste);
    IO_SET(data, 7, 7, S->wdt.rstcsr.wovf);
    return data;

  //SBYCR: standby control register
  case 0xfffffe91:
    IO_SET(data, 0, 0, S->sbycr.sci);
    IO_SET(data, 1, 1, S->sbycr.frt);
    IO_SET(data, 2, 2, S->sbycr.divu);
    IO_SET(data, 3, 3, S->sbycr.mult);
    IO_SET(data, 4, 4, S->sbycr.dmac);
    IO_SET(data, 6, 6, S->sbycr.hiz);
    IO_SET(data, 7, 7, S->sbycr.sby);
    return data;

  //CCR: cache control register
  case 0xfffffe92:
  case 0xfffffe93:
    IO_SET(data, 0, 0, S->cache.enable);
    IO_SET(data, 1, 1, S->cache.disableCode);
    IO_SET(data, 2, 2, S->cache.disableData);
    IO_SET(data, 3, 3, S->cache.twoWay == 2);
    IO_SET(data, 4, 4, 0);  //cache purge always reads as 0
    IO_SET(data, 6, 7, S->cache.waySelect);
    return data;

  //ICR: interrupt control register
  case 0xfffffee0:
    IO_SET(data, 0, 0, S->intc.icr.nmie);
    IO_SET(data, 7, 7, S->intc.icr.nmil);
    return data;
  case 0xfffffee1:
    IO_SET(data, 0, 0, S->intc.icr.vecmd);
    return data;

  //IPRA: interrupt priority level setting register A
  case 0xfffffee2:
    IO_SET(data, 0, 3, S->intc.ipra.dmacip);
    IO_SET(data, 4, 7, S->intc.ipra.divuip);
    return data;
  case 0xfffffee3:
    IO_SET(data, 4, 7, S->intc.ipra.wdtip);
    return data;

  //VCRWDT: vector number setting register WDT
  case 0xfffffee4:
    IO_SET(data, 0, 6, S->intc.vcrwdt.witv);
    return data;
  case 0xfffffee5:
    IO_SET(data, 0, 6, S->intc.vcrwdt.bcmv);
    return data;

  //DVSR: divisor register
  case 0xffffff00: return ((u8) (S->divu.dvsr >> 3 * 8));
  case 0xffffff01: return ((u8) (S->divu.dvsr >> 2 * 8));
  case 0xffffff02: return ((u8) (S->divu.dvsr >> 1 * 8));
  case 0xffffff03: return ((u8) (S->divu.dvsr >> 0 * 8));

  //DVDNT: dividend register L for 32-bit division
  case 0xffffff04: return ((u8) (S->divu.dvdntl >> 3 * 8));
  case 0xffffff05: return ((u8) (S->divu.dvdntl >> 2 * 8));
  case 0xffffff06: return ((u8) (S->divu.dvdntl >> 1 * 8));
  case 0xffffff07: return ((u8) (S->divu.dvdntl >> 0 * 8));

  //DVCR: division control register
  case 0xffffff08: return data;
  case 0xffffff09: return data;
  case 0xffffff0a: return data;
  case 0xffffff0b:
    IO_SET(data, 0, 0, S->divu.dvcr.ovf);
    IO_SET(data, 1, 1, S->divu.dvcr.ovfie);
    return data;

  //VCRDIV: vector number setting register for division
  case 0xffffff0c: return data;
  case 0xffffff0d: return data;
  case 0xffffff0e: return data;
  case 0xffffff0f:
    IO_SET(data, 0, 6, S->divu.vcrdiv);
    return data;

  //DVDNTH: dividend register H
  case 0xffffff10: case 0xffffff18: return ((u8) (S->divu.dvdnth >> 3 * 8));
  case 0xffffff11: case 0xffffff19: return ((u8) (S->divu.dvdnth >> 2 * 8));
  case 0xffffff12: case 0xffffff1a: return ((u8) (S->divu.dvdnth >> 1 * 8));
  case 0xffffff13: case 0xffffff1b: return ((u8) (S->divu.dvdnth >> 0 * 8));

  //DVDNTL: dividend register L
  case 0xffffff14: case 0xffffff1c: return ((u8) (S->divu.dvdntl >> 3 * 8));
  case 0xffffff15: case 0xffffff1d: return ((u8) (S->divu.dvdntl >> 2 * 8));
  case 0xffffff16: case 0xffffff1e: return ((u8) (S->divu.dvdntl >> 1 * 8));
  case 0xffffff17: case 0xffffff1f: return ((u8) (S->divu.dvdntl >> 0 * 8));

  //BARA: break address register A
  case 0xffffff40: return ((u8) (S->ubc.bara >> 3 * 8));
  case 0xffffff41: return ((u8) (S->ubc.bara >> 2 * 8));
  case 0xffffff42: return ((u8) (S->ubc.bara >> 1 * 8));
  case 0xffffff43: return ((u8) (S->ubc.bara >> 0 * 8));

  //BAMRA: break address mask register A
  case 0xffffff44: return ((u8) (S->ubc.bamra >> 3 * 8));
  case 0xffffff45: return ((u8) (S->ubc.bamra >> 2 * 8));
  case 0xffffff46: return ((u8) (S->ubc.bamra >> 1 * 8));
  case 0xffffff47: return ((u8) (S->ubc.bamra >> 0 * 8));

  //BBRA: break bus register A
  case 0xffffff48: return data;
  case 0xffffff49:
    IO_SET(data, 0, 1, S->ubc.bbra.sza);
    IO_SET(data, 2, 3, S->ubc.bbra.rwa);
    IO_SET(data, 4, 5, S->ubc.bbra.ida);
    IO_SET(data, 6, 7, S->ubc.bbra.cpa);
    return data;

  //BARB: break address register B
  case 0xffffff60: return ((u8) (S->ubc.barb >> 3 * 8));
  case 0xffffff61: return ((u8) (S->ubc.barb >> 2 * 8));
  case 0xffffff62: return ((u8) (S->ubc.barb >> 1 * 8));
  case 0xffffff63: return ((u8) (S->ubc.barb >> 0 * 8));

  //BAMRB: break address mask register B
  case 0xffffff64: return ((u8) (S->ubc.bamrb >> 3 * 8));
  case 0xffffff65: return ((u8) (S->ubc.bamrb >> 2 * 8));
  case 0xffffff66: return ((u8) (S->ubc.bamrb >> 1 * 8));
  case 0xffffff67: return ((u8) (S->ubc.bamrb >> 0 * 8));

  //BBRB: break bus register B
  case 0xffffff68: return data;
  case 0xffffff69:
    IO_SET(data, 0, 1, S->ubc.bbrb.szb);
    IO_SET(data, 2, 3, S->ubc.bbrb.rwb);
    IO_SET(data, 4, 5, S->ubc.bbrb.idb);
    IO_SET(data, 6, 7, S->ubc.bbrb.cpb);
    return data;

  //BDRB: break data register B
  case 0xffffff70: return ((u8) (S->ubc.bdrb >> 3 * 8));
  case 0xffffff71: return ((u8) (S->ubc.bdrb >> 2 * 8));
  case 0xffffff72: return ((u8) (S->ubc.bdrb >> 1 * 8));
  case 0xffffff73: return ((u8) (S->ubc.bdrb >> 0 * 8));

  //BDMRB: break data mask register B
  case 0xffffff74: return ((u8) (S->ubc.bdmrb >> 3 * 8));
  case 0xffffff75: return ((u8) (S->ubc.bdmrb >> 2 * 8));
  case 0xffffff76: return ((u8) (S->ubc.bdmrb >> 1 * 8));
  case 0xffffff77: return ((u8) (S->ubc.bdmrb >> 0 * 8));

  //BRCR: break control register
  case 0xffffff78:
    IO_SET(data, 2, 2, S->ubc.brcr.pcba);
    IO_SET(data, 4, 4, S->ubc.brcr.umd);
    IO_SET(data, 5, 5, S->ubc.brcr.ebbe);
    IO_SET(data, 6, 6, S->ubc.brcr.cmfpa);
    IO_SET(data, 7, 7, S->ubc.brcr.cmfca);
    return data;
  case 0xffffff79:
    IO_SET(data, 2, 2, S->ubc.brcr.pcbb);
    IO_SET(data, 3, 3, S->ubc.brcr.dbeb);
    IO_SET(data, 4, 4, S->ubc.brcr.seq);
    IO_SET(data, 6, 6, S->ubc.brcr.cmfpb);
    IO_SET(data, 7, 7, S->ubc.brcr.cmfcb);
    return data;

  //SAR0: DMA source address register 0
  case 0xffffff80: return ((u8) (S->dmac.sar[0] >> 3 * 8));
  case 0xffffff81: return ((u8) (S->dmac.sar[0] >> 2 * 8));
  case 0xffffff82: return ((u8) (S->dmac.sar[0] >> 1 * 8));
  case 0xffffff83: return ((u8) (S->dmac.sar[0] >> 0 * 8));

  //DAR0: DMA destination address register 0
  case 0xffffff84: return ((u8) (S->dmac.dar[0] >> 3 * 8));
  case 0xffffff85: return ((u8) (S->dmac.dar[0] >> 2 * 8));
  case 0xffffff86: return ((u8) (S->dmac.dar[0] >> 1 * 8));
  case 0xffffff87: return ((u8) (S->dmac.dar[0] >> 0 * 8));

  //TCR0: DMA transfer count register 0
  case 0xffffff88: return data;
  case 0xffffff89: return ((u8) (S->dmac.tcr[0] >> 2 * 8));
  case 0xffffff8a: return ((u8) (S->dmac.tcr[0] >> 1 * 8));
  case 0xffffff8b: return ((u8) (S->dmac.tcr[0] >> 0 * 8));

  //CHCR0: DMA channel control register 0
  case 0xffffff8c: return data;
  case 0xffffff8d: return data;
  case 0xffffff8e:
    IO_SET(data, 0, 0, S->dmac.chcr[0].am);
    IO_SET(data, 1, 1, S->dmac.chcr[0].ar);
    IO_SET(data, 2, 2, BIT(S->dmac.chcr[0].ts, 0));
    IO_SET(data, 3, 3, BIT(S->dmac.chcr[0].ts, 1));
    IO_SET(data, 4, 4, BIT(S->dmac.chcr[0].sm, 0));
    IO_SET(data, 5, 5, BIT(S->dmac.chcr[0].sm, 1));
    IO_SET(data, 6, 6, BIT(S->dmac.chcr[0].dm, 0));
    IO_SET(data, 7, 7, BIT(S->dmac.chcr[0].dm, 1));
    return data;
  case 0xffffff8f:
    IO_SET(data, 0, 0, S->dmac.chcr[0].de);
    IO_SET(data, 1, 1, S->dmac.chcr[0].te);
    IO_SET(data, 2, 2, S->dmac.chcr[0].ie);
    IO_SET(data, 3, 3, S->dmac.chcr[0].ta);
    IO_SET(data, 4, 4, S->dmac.chcr[0].tb);
    IO_SET(data, 5, 5, S->dmac.chcr[0].dl);
    IO_SET(data, 6, 6, S->dmac.chcr[0].ds);
    IO_SET(data, 7, 7, S->dmac.chcr[0].al);
    return data;

  //SAR1: DMA source address register 1
  case 0xffffff90: return ((u8) (S->dmac.sar[1] >> 3 * 8));
  case 0xffffff91: return ((u8) (S->dmac.sar[1] >> 2 * 8));
  case 0xffffff92: return ((u8) (S->dmac.sar[1] >> 1 * 8));
  case 0xffffff93: return ((u8) (S->dmac.sar[1] >> 0 * 8));

  //DAR1: DMA destination address register 1
  case 0xffffff94: return ((u8) (S->dmac.dar[1] >> 3 * 8));
  case 0xffffff95: return ((u8) (S->dmac.dar[1] >> 2 * 8));
  case 0xffffff96: return ((u8) (S->dmac.dar[1] >> 1 * 8));
  case 0xffffff97: return ((u8) (S->dmac.dar[1] >> 0 * 8));

  //TCR1: DMA transfer count register 1
  case 0xffffff98: return data;
  case 0xffffff99: return ((u8) (S->dmac.tcr[1] >> 2 * 8));
  case 0xffffff9a: return ((u8) (S->dmac.tcr[1] >> 1 * 8));
  case 0xffffff9b: return ((u8) (S->dmac.tcr[1] >> 0 * 8));

  //CHCR1: DMA channel control register 1
  case 0xffffff9c: return data;
  case 0xffffff9d: return data;
  case 0xffffff9e:
    IO_SET(data, 0, 0, S->dmac.chcr[1].am);
    IO_SET(data, 1, 1, S->dmac.chcr[1].ar);
    IO_SET(data, 2, 2, BIT(S->dmac.chcr[1].ts, 0));
    IO_SET(data, 3, 3, BIT(S->dmac.chcr[1].ts, 1));
    IO_SET(data, 4, 4, BIT(S->dmac.chcr[1].sm, 0));
    IO_SET(data, 5, 5, BIT(S->dmac.chcr[1].sm, 1));
    IO_SET(data, 6, 6, BIT(S->dmac.chcr[1].dm, 0));
    IO_SET(data, 7, 7, BIT(S->dmac.chcr[1].dm, 1));
    return data;
  case 0xffffff9f:
    IO_SET(data, 0, 0, S->dmac.chcr[1].de);
    IO_SET(data, 1, 1, S->dmac.chcr[1].te);
    IO_SET(data, 2, 2, S->dmac.chcr[1].ie);
    IO_SET(data, 3, 3, S->dmac.chcr[1].ta);
    IO_SET(data, 4, 4, S->dmac.chcr[1].tb);
    IO_SET(data, 5, 5, S->dmac.chcr[1].dl);
    IO_SET(data, 6, 6, S->dmac.chcr[1].ds);
    IO_SET(data, 7, 7, S->dmac.chcr[1].al);
    return data;

  //VCRDMA0: DMA vector number register 0
  case 0xffffffa0: return data;
  case 0xffffffa1: return data;
  case 0xffffffa2: return data;
  case 0xffffffa3: return S->dmac.vcrdma[0];

  //VCRDMA1: DMA vector number register 1
  case 0xffffffa8: return data;
  case 0xffffffa9: return data;
  case 0xffffffaa: return data;
  case 0xffffffab: return S->dmac.vcrdma[1];

  //DMAOR: DMA operation register
  case 0xffffffb0: return data;
  case 0xffffffb1: return data;
  case 0xffffffb2: return data;
  case 0xffffffb3:
    IO_SET(data, 0, 0, S->dmac.dmaor.dme);
    IO_SET(data, 1, 1, S->dmac.dmaor.nmif);
    IO_SET(data, 2, 2, S->dmac.dmaor.ae);
    IO_SET(data, 3, 3, S->dmac.dmaor.pr);
    return data;

  //BCR1: bus control register 1
  case 0xffffffe0: return data;
  case 0xffffffe1: return data;
  case 0xffffffe2:
    IO_SET(data, 0, 1, S->bsc.bcr1.ahlw);
    IO_SET(data, 2, 2, S->bsc.bcr1.pshr);
    IO_SET(data, 3, 3, S->bsc.bcr1.bstrom);
    IO_SET(data, 4, 4, S->bsc.bcr1.a2endian);
    IO_SET(data, 7, 7, S->bsc.bcr1.master);
    return data;
  case 0xffffffe3:
    IO_SET(data, 0, 2, S->bsc.bcr1.dram);
    IO_SET(data, 4, 5, S->bsc.bcr1.a0lw);
    IO_SET(data, 6, 7, S->bsc.bcr1.a1lw);
    return data;

  //BCR2: bus control register 2
  case 0xffffffe4: return data;
  case 0xffffffe5: return data;
  case 0xffffffe6: return data;
  case 0xffffffe7:
    IO_SET(data, 2, 3, S->bsc.bcr2.a1sz);
    IO_SET(data, 4, 5, S->bsc.bcr2.a2sz);
    IO_SET(data, 6, 7, S->bsc.bcr2.a3sz);
    return data;

  //WCR: wait control register 
  case 0xffffffe8: return data;
  case 0xffffffe9: return data;
  case 0xffffffea:
    IO_SET(data, 0, 1, S->bsc.wcr.iw0);
    IO_SET(data, 2, 3, S->bsc.wcr.iw1);
    IO_SET(data, 4, 5, S->bsc.wcr.iw2);
    IO_SET(data, 6, 7, S->bsc.wcr.iw3);
    return data;
  case 0xffffffeb:
    IO_SET(data, 0, 1, S->bsc.wcr.w0);
    IO_SET(data, 2, 3, S->bsc.wcr.w1);
    IO_SET(data, 4, 5, S->bsc.wcr.w2);
    IO_SET(data, 6, 7, S->bsc.wcr.w3);
    return data;

  //MCR: individual memory control register
  case 0xffffffec: return data;
  case 0xffffffed: return data;
  case 0xffffffee:
    IO_SET(data, 1, 1, S->bsc.mcr.rasd);
    IO_SET(data, 2, 2, S->bsc.mcr.be);
    IO_SET(data, 3, 3, BIT(S->bsc.mcr.tras, 0));
    IO_SET(data, 4, 4, BIT(S->bsc.mcr.tras, 1));
    IO_SET(data, 5, 5, S->bsc.mcr.trwl);
    IO_SET(data, 6, 6, S->bsc.mcr.rcd);
    IO_SET(data, 7, 7, S->bsc.mcr.trp);
    return data;
  case 0xffffffef:
    IO_SET(data, 2, 2, S->bsc.mcr.rmode);
    IO_SET(data, 3, 3, S->bsc.mcr.rfsh);
    IO_SET(data, 4, 4, BIT(S->bsc.mcr.amx, 0));
    IO_SET(data, 5, 5, BIT(S->bsc.mcr.amx, 1));
    IO_SET(data, 6, 6, S->bsc.mcr.sz);
    IO_SET(data, 7, 7, BIT(S->bsc.mcr.amx, 2));
    return data;

  //RTCSR: refresh timer control/status register
  case 0xfffffff0: return data;
  case 0xfffffff1: return data;
  case 0xfffffff2: return data;
  case 0xfffffff3:
    IO_SET(data, 3, 5, S->bsc.rtcsr.cks);
    IO_SET(data, 6, 6, S->bsc.rtcsr.cmie);
    IO_SET(data, 7, 7, S->bsc.rtcsr.cmf);
    return data;

  //RTCNT: refresh timer counter
  case 0xfffffff4: return data;
  case 0xfffffff5: return data;
  case 0xfffffff6: return data;
  case 0xfffffff7:
    IO_SET(data, 0, 7, S->bsc.rtcnt);
    return data;

  //RTCOR: refresh time constant register
  case 0xfffffff8: return data;
  case 0xfffffff9: return data;
  case 0xfffffffa: return data;
  case 0xfffffffb:
    IO_SET(data, 0, 7, S->bsc.rtcor);
    return data;

  }

  return data;
}

static void shInternalWriteByte(struct SH2* S, u32 address, u8 data) {
  switch(address) {

  //SMR: serial mode register
  case 0xfffffe00:
    S->sci.smr.cks  = BITS(data, 0, 1);
    S->sci.smr.mp   = BIT(data, 2);
    S->sci.smr.stop = BIT(data, 3);
    S->sci.smr.oe   = BIT(data, 4);
    S->sci.smr.pe   = BIT(data, 5);
    S->sci.smr.chr  = BIT(data, 6);
    S->sci.smr.ca   = BIT(data, 7);
    return;

  //BRR: bit rate register
  case 0xfffffe01:
    S->sci.brr = BITS(data, 0, 7);
    return;

  //SCR: serial control register
  case 0xfffffe02: {
    bool te = S->sci.scr.te;
    S->sci.scr.cke  = BITS(data, 0, 1);
    S->sci.scr.teie = BIT(data, 2);
    S->sci.scr.mpie = BIT(data, 3);
    S->sci.scr.re   = BIT(data, 4);
    S->sci.scr.te   = BIT(data, 5);
    S->sci.scr.rie  = BIT(data, 6);
    S->sci.scr.tie  = BIT(data, 7);
    if(te && !S->sci.scr.te) S->sci.ssr.tdre = 1;
    return;
  }

  //TDR: transmit data register
  case 0xfffffe03:
    S->sci.tdr = BITS(data, 0, 7);
    return;

  //SSR: serial status register
  case 0xfffffe04: {
    bool tdre = S->sci.ssr.tdre;
    S->sci.ssr.mpbt  = BIT(data, 0);
  //S->sci.ssr.mpb   = IO_SET(data, 1, 1, readonly);
  //S->sci.ssr.tend  = IO_SET(data, 2, 2, readonly);
    S->sci.ssr.per  &= BIT(data, 3);
    S->sci.ssr.fer  &= BIT(data, 4);
    S->sci.ssr.orer &= BIT(data, 5);
    S->sci.ssr.rdrf &= BIT(data, 6);
    S->sci.ssr.tdre &= BIT(data, 7);
    if(tdre && !S->sci.ssr.tdre) shSciRun(S);
    return;
  }

  //RDR: receive data register
  case 0xfffffe05:
    S->sci.rdr = BITS(data, 0, 7);
    return;

  //TIER: timer interrupt enable register
  case 0xfffffe10:
    S->frt.tier.ovie  = BIT(data, 1);
    S->frt.tier.ocibe = BIT(data, 2);
    S->frt.tier.ociae = BIT(data, 3);
    S->frt.tier.icie  = BIT(data, 7);
    return;

  //FTCSR: free-running timer control/status register
  case 0xfffffe11:
    S->frt.ftcsr.cclra = BIT(data, 0);
    S->frt.ftcsr.ovf  &= BIT(data, 1);
    S->frt.ftcsr.ocfb &= BIT(data, 2);
    S->frt.ftcsr.ocfa &= BIT(data, 3);
    S->frt.ftcsr.icf  &= BIT(data, 7);
    return;

  //FRC: free-running counter
  case 0xfffffe12: IO_BYTE(S->frt.frc, 1, data); return;
  case 0xfffffe13: IO_BYTE(S->frt.frc, 0, data); return;

  //OCRA/OCRB: output compare registers A and B
  case 0xfffffe14:
    if(S->frt.tocr.ocrs == 0) IO_BYTE(S->frt.ocra, 1, data);
    if(S->frt.tocr.ocrs == 1) IO_BYTE(S->frt.ocrb, 1, data);
    return;
  case 0xfffffe15:
    if(S->frt.tocr.ocrs == 0) IO_BYTE(S->frt.ocra, 0, data);
    if(S->frt.tocr.ocrs == 1) IO_BYTE(S->frt.ocrb, 0, data);
    return;

  //TCR: timer control register
  case 0xfffffe16:
    S->frt.tcr.cks  = BITS(data, 0, 1);
    S->frt.tcr.iedg = BIT(data, 2);
    return;

  //TOCR: timer output compare control register
  case 0xfffffe17:
    S->frt.tocr.olvlb = BIT(data, 0);
    S->frt.tocr.olvla = BIT(data, 1);
    S->frt.tocr.ocrs  = BIT(data, 4);
    return;

  //FICR: input capture register (read-only)
  case 0xfffffe18: return;
  case 0xfffffe19: return;

  //IPRB: interrupt priority level setting register B
  case 0xfffffe60:
    S->intc.iprb.frtip = BITS(data, 0, 3);
    S->intc.iprb.sciip = BITS(data, 4, 7);
    return;
  case 0xfffffe61: return;

  //VCRA: vector number setting register A
  case 0xfffffe62:
    S->intc.vcra.serv = BITS(data, 0, 6);
    return;
  case 0xfffffe63:
    S->intc.vcra.srxv = BITS(data, 0, 6);
    return;

  //VCRB: vector number setting register B
  case 0xfffffe64:
    S->intc.vcrb.stxv = BITS(data, 0, 6);
    return;
  case 0xfffffe65:
    S->intc.vcrb.stev = BITS(data, 0, 6);
    return;

  //VCRC: vector number setting register C
  case 0xfffffe66:
    S->intc.vcrc.ficv = BITS(data, 0, 6);
    return;
  case 0xfffffe67:
    S->intc.vcrc.focv = BITS(data, 0, 6);
    return;

  //VCRD: vector number setting register D
  case 0xfffffe68:
    S->intc.vcrd.fovv = BITS(data, 0, 6);
    return;
  case 0xfffffe69: return;

  //DRCR0: DMA request/response selection control register 0
  case 0xfffffe71:
    S->dmac.drcr[0] = BITS(data, 0, 1);
    return;

  //DRCR1: DMA request/response selection control register 1
  case 0xfffffe72:
    S->dmac.drcr[1] = BITS(data, 0, 1);
    return;

  //WTCSR/WTCNT select
  case 0xfffffe80:
    S->wdt.select = BITS(data, 0, 7);
    return;

  //WTCSR/WTCNT data
  case 0xfffffe81:
    //WTCSR: watchdog timer control/status register
    if(S->wdt.select == 0xa5) {
       S->wdt.wtcsr.cks  = BITS(data, 0, 2);
       S->wdt.wtcsr.tme  = BIT(data, 5);
       S->wdt.wtcsr.wtit = BIT(data, 6);
       S->wdt.wtcsr.ovf &= BIT(data, 7);
       if(!S->wdt.wtcsr.tme) S->wdt.wtcnt = 0;
    }

    //WTCNT: watchdog timer counter
    if(S->wdt.select == 0x5a) {
      S->wdt.wtcnt = BITS(data, 0, 7);
    }
    return;

  //RSTCSR: reset control/status register
  case 0xfffffe83:
    S->wdt.rstcsr.rsts = BIT(data, 5);
    S->wdt.rstcsr.rste = BIT(data, 6);
    S->wdt.rstcsr.wovf = BIT(data, 7);
    return;

  //SBYCR: standby control register
  case 0xfffffe91:
    S->sbycr.sci  = BIT(data, 0);
    S->sbycr.frt  = BIT(data, 1);
    S->sbycr.divu = BIT(data, 2);
    S->sbycr.mult = BIT(data, 3);
    S->sbycr.dmac = BIT(data, 4);
    S->sbycr.hiz  = BIT(data, 6);
    S->sbycr.sby  = BIT(data, 7);
    return;

  //CCR: cache control register
  case 0xfffffe92:
  case 0xfffffe93:
    S->cache.enable      = BIT(data, 0);
    S->cache.disableCode = BIT(data, 1);
    S->cache.disableData = BIT(data, 2);
    S->cache.twoWay      = BIT(data, 3) ? 2 : 0;
    S->cache.waySelect   = BITS(data, 6, 7);
    if(BIT(data, 3)) shCachePurge(S, 2);  //purge ways 0-1
    if(BIT(data, 4)) shCachePurge(S, 4);  //purge ways 0-3
    return;

  //ICR: interrupt control register
  case 0xfffffee0:
    S->intc.icr.nmie = BIT(data, 0);
  //S->intc.icr.nmil = IO_SET(data, 7, 7, readonly);
    return;
  case 0xfffffee1:
    S->intc.icr.vecmd = BIT(data, 0);
    return;

  //IPRA: interrupt priority level setting register A
  case 0xfffffee2:
    S->intc.ipra.dmacip = BITS(data, 0, 3);
    S->intc.ipra.divuip = BITS(data, 4, 7);
    return;
  case 0xfffffee3:
    S->intc.ipra.wdtip = BITS(data, 4, 7);
    return;

  //VCRWDT: vector number setting register WDT
  case 0xfffffee4:
    S->intc.vcrwdt.witv = BITS(data, 0, 6);
    return;
  case 0xfffffee5:
    S->intc.vcrwdt.bcmv = BITS(data, 0, 6);
    return;

  //DVSR: divisor register
  case 0xffffff00: IO_BYTE(S->divu.dvsr, 3, data); return;
  case 0xffffff01: IO_BYTE(S->divu.dvsr, 2, data); return;
  case 0xffffff02: IO_BYTE(S->divu.dvsr, 1, data); return;
  case 0xffffff03: IO_BYTE(S->divu.dvsr, 0, data); return;

  //DVDNT: dividend register L for 32-bit division
  case 0xffffff04: IO_BYTE(S->divu.dvdntl, 3, data); return;
  case 0xffffff05: IO_BYTE(S->divu.dvdntl, 2, data); return;
  case 0xffffff06: IO_BYTE(S->divu.dvdntl, 1, data); return;
  case 0xffffff07: IO_BYTE(S->divu.dvdntl, 0, data); {
    if(S->divu.dvsr) {
      i32 dividend  = (i32)S->divu.dvdntl;
      i32 quotient  = shQuotient(dividend, (i32) S->divu.dvsr);
      i32 remainder = shRemainder(dividend, (i32) S->divu.dvsr);
      S->divu.dvdntl = quotient;
      S->divu.dvdnth = remainder;
    } else {
      //division by zero
      S->divu.dvdntl = +0x7fffffff;
      S->divu.dvcr.ovf = 1;
    }
    return;
  }

  //DVCR: division control register
  case 0xffffff08: return;
  case 0xffffff09: return;
  case 0xffffff0a: return;
  case 0xffffff0b:
    S->divu.dvcr.ovf   = BIT(data, 0);
    S->divu.dvcr.ovfie = BIT(data, 1);
    return;

  //VCRDIV: vector number setting register for division
  case 0xffffff0c: return;
  case 0xffffff0d: return;
  case 0xffffff0e: return;
  case 0xffffff0f:
    S->divu.vcrdiv = BITS(data, 0, 6);
    return;

  //DVDNTH: dividend register H
  case 0xffffff10: case 0xffffff18: IO_BYTE(S->divu.dvdnth, 3, data); return;
  case 0xffffff11: case 0xffffff19: IO_BYTE(S->divu.dvdnth, 2, data); return;
  case 0xffffff12: case 0xffffff1a: IO_BYTE(S->divu.dvdnth, 1, data); return;
  case 0xffffff13: case 0xffffff1b: IO_BYTE(S->divu.dvdnth, 0, data); return;

  //DVDNTL: dividend register L
  case 0xffffff14: case 0xffffff1c: IO_BYTE(S->divu.dvdntl, 3, data); return;
  case 0xffffff15: case 0xffffff1d: IO_BYTE(S->divu.dvdntl, 2, data); return;
  case 0xffffff16: case 0xffffff1e: IO_BYTE(S->divu.dvdntl, 1, data); return;
  case 0xffffff17: case 0xffffff1f: IO_BYTE(S->divu.dvdntl, 0, data); {
    if(S->divu.dvsr) {
      i64 dividend  = (i64)S->divu.dvdnth << 32 | (i64)S->divu.dvdntl << 0;
      i64 quotient  = shQuotient(dividend, (i32) S->divu.dvsr);
      i32 remainder = shRemainder(dividend, (i32) S->divu.dvsr);
      S->divu.dvdntl = quotient;
      S->divu.dvdnth = remainder;
      if(quotient > +0x7fff7fffLL) {
        //overflow
        S->divu.dvdntl = +0x7fffffff;
        S->divu.dvcr.ovf = 1;
      }
      if(quotient < -0x80000000LL) {
        //underflow
        S->divu.dvdntl = -0x80000000;
        S->divu.dvcr.ovf = 1;
      }
    } else {
      //division by zero
      S->divu.dvdntl = +0x7fffffff;
      S->divu.dvcr.ovf = 1;
    }
    return;
  }

  //BARA: break address register A
  case 0xffffff40: IO_BYTE(S->ubc.bara, 3, data); return;
  case 0xffffff41: IO_BYTE(S->ubc.bara, 2, data); return;
  case 0xffffff42: IO_BYTE(S->ubc.bara, 1, data); return;
  case 0xffffff43: IO_BYTE(S->ubc.bara, 0, data); return;

  //BAMRA: break address mask register A
  case 0xffffff44: IO_BYTE(S->ubc.bamra, 3, data); return;
  case 0xffffff45: IO_BYTE(S->ubc.bamra, 2, data); return;
  case 0xffffff46: IO_BYTE(S->ubc.bamra, 1, data); return;
  case 0xffffff47: IO_BYTE(S->ubc.bamra, 0, data); return;

  //BBRA: break bus register A
  case 0xffffff48: return;
  case 0xffffff49:
    S->ubc.bbra.sza = BITS(data, 0, 1);
    S->ubc.bbra.rwa = BITS(data, 2, 3);
    S->ubc.bbra.ida = BITS(data, 4, 5);
    S->ubc.bbra.cpa = BITS(data, 6, 7);
    return;

  //BARB: break address register B
  case 0xffffff60: IO_BYTE(S->ubc.barb, 3, data); return;
  case 0xffffff61: IO_BYTE(S->ubc.barb, 2, data); return;
  case 0xffffff62: IO_BYTE(S->ubc.barb, 1, data); return;
  case 0xffffff63: IO_BYTE(S->ubc.barb, 0, data); return;

  //BAMRB: break address mask register B
  case 0xffffff64: IO_BYTE(S->ubc.bamrb, 3, data); return;
  case 0xffffff65: IO_BYTE(S->ubc.bamrb, 2, data); return;
  case 0xffffff66: IO_BYTE(S->ubc.bamrb, 1, data); return;
  case 0xffffff67: IO_BYTE(S->ubc.bamrb, 0, data); return;

  //BBRB: break bus register B
  case 0xffffff68: return;
  case 0xffffff69:
    S->ubc.bbrb.szb = BITS(data, 0, 1);
    S->ubc.bbrb.rwb = BITS(data, 2, 3);
    S->ubc.bbrb.idb = BITS(data, 4, 5);
    S->ubc.bbrb.cpb = BITS(data, 6, 7);
    return;

  //BDRB: break data register B
  case 0xffffff70: IO_BYTE(S->ubc.bdrb, 3, data); return;
  case 0xffffff71: IO_BYTE(S->ubc.bdrb, 2, data); return;
  case 0xffffff72: IO_BYTE(S->ubc.bdrb, 1, data); return;
  case 0xffffff73: IO_BYTE(S->ubc.bdrb, 0, data); return;

  //BDMRB: break data mask register B
  case 0xffffff74: IO_BYTE(S->ubc.bdmrb, 3, data); return;
  case 0xffffff75: IO_BYTE(S->ubc.bdmrb, 2, data); return;
  case 0xffffff76: IO_BYTE(S->ubc.bdmrb, 1, data); return;
  case 0xffffff77: IO_BYTE(S->ubc.bdmrb, 0, data); return;

  //BRCR: break control register
  case 0xffffff78:
    S->ubc.brcr.pcba  = BIT(data, 2);
    S->ubc.brcr.umd   = BIT(data, 4);
    S->ubc.brcr.ebbe  = BIT(data, 5);
    S->ubc.brcr.cmfpa = BIT(data, 6);
    S->ubc.brcr.cmfca = BIT(data, 7);
    return;
  case 0xffffff79:
    S->ubc.brcr.pcbb  = BIT(data, 2);
    S->ubc.brcr.dbeb  = BIT(data, 3);
    S->ubc.brcr.seq   = BIT(data, 4);
    S->ubc.brcr.cmfpb = BIT(data, 6);
    S->ubc.brcr.cmfcb = BIT(data, 7);
    return;

  //SAR0: DMA source address register 0
  case 0xffffff80: IO_BYTE(S->dmac.sar[0], 3, data); return;
  case 0xffffff81: IO_BYTE(S->dmac.sar[0], 2, data); return;
  case 0xffffff82: IO_BYTE(S->dmac.sar[0], 1, data); return;
  case 0xffffff83: IO_BYTE(S->dmac.sar[0], 0, data); return;

  //DAR0: DMA destination address register 0
  case 0xffffff84: IO_BYTE(S->dmac.dar[0], 3, data); return;
  case 0xffffff85: IO_BYTE(S->dmac.dar[0], 2, data); return;
  case 0xffffff86: IO_BYTE(S->dmac.dar[0], 1, data); return;
  case 0xffffff87: IO_BYTE(S->dmac.dar[0], 0, data); return;

  //TCR0: DMA transfer count register 0
  case 0xffffff88: return;
  case 0xffffff89: IO_BYTE(S->dmac.tcr[0], 2, data); return;
  case 0xffffff8a: IO_BYTE(S->dmac.tcr[0], 1, data); return;
  case 0xffffff8b: IO_BYTE(S->dmac.tcr[0], 0, data); return;

  //CHCR0: DMA channel control register 0
  case 0xffffff8c: return;
  case 0xffffff8d: return;
  case 0xffffff8e:
    S->dmac.chcr[0].am  = BIT(data, 0);
    S->dmac.chcr[0].ar  = BIT(data, 1);
    S->dmac.chcr[0].ts  = BITS(data, 2, 3);
    S->dmac.chcr[0].sm  = BITS(data, 4, 5);
    S->dmac.chcr[0].dm  = BITS(data, 6, 7);
    return;
  case 0xffffff8f:
    S->dmac.chcr[0].de  = BIT(data, 0);
    S->dmac.chcr[0].te &= BIT(data, 1);
    S->dmac.chcr[0].ie  = BIT(data, 2);
    S->dmac.chcr[0].ta  = BIT(data, 3);
    S->dmac.chcr[0].tb  = BIT(data, 4);
    S->dmac.chcr[0].dl  = BIT(data, 5);
    S->dmac.chcr[0].ds  = BIT(data, 6);
    S->dmac.chcr[0].al  = BIT(data, 7);
    return;

  //SAR1: DMA source address register 1
  case 0xffffff90: IO_BYTE(S->dmac.sar[1], 3, data); return;
  case 0xffffff91: IO_BYTE(S->dmac.sar[1], 2, data); return;
  case 0xffffff92: IO_BYTE(S->dmac.sar[1], 1, data); return;
  case 0xffffff93: IO_BYTE(S->dmac.sar[1], 0, data); return;

  //DAR1: DMA destination address register 1
  case 0xffffff94: IO_BYTE(S->dmac.dar[1], 3, data); return;
  case 0xffffff95: IO_BYTE(S->dmac.dar[1], 2, data); return;
  case 0xffffff96: IO_BYTE(S->dmac.dar[1], 1, data); return;
  case 0xffffff97: IO_BYTE(S->dmac.dar[1], 0, data); return;

  //TCR1: DMA transfer count register 1
  case 0xffffff98: return;
  case 0xffffff99: IO_BYTE(S->dmac.tcr[1], 2, data); return;
  case 0xffffff9a: IO_BYTE(S->dmac.tcr[1], 1, data); return;
  case 0xffffff9b: IO_BYTE(S->dmac.tcr[1], 0, data); return;

  //CHCR1: DMA channel control register 1
  case 0xffffff9c: return;
  case 0xffffff9d: return;
  case 0xffffff9e:
    S->dmac.chcr[1].am  = BIT(data, 0);
    S->dmac.chcr[1].ar  = BIT(data, 1);
    S->dmac.chcr[1].ts  = BITS(data, 2, 3);
    S->dmac.chcr[1].sm  = BITS(data, 4, 5);
    S->dmac.chcr[1].dm  = BITS(data, 6, 7);
    return;
  case 0xffffff9f:
    S->dmac.chcr[1].de  = BIT(data, 0);
    S->dmac.chcr[1].te &= BIT(data, 1);
    S->dmac.chcr[1].ie  = BIT(data, 2);
    S->dmac.chcr[1].ta  = BIT(data, 3);
    S->dmac.chcr[1].tb  = BIT(data, 4);
    S->dmac.chcr[1].dl  = BIT(data, 5);
    S->dmac.chcr[1].ds  = BIT(data, 6);
    S->dmac.chcr[1].al  = BIT(data, 7);
    return;

  //VCRDMA0: DMA vector number register 0
  case 0xffffffa0: return;
  case 0xffffffa1: return;
  case 0xffffffa2: return;
  case 0xffffffa3:
    S->dmac.vcrdma[0] = BITS(data, 0, 7);
    return;

  //VCRDMA1: DMA vector number register 1
  case 0xffffffa8: return;
  case 0xffffffa9: return;
  case 0xffffffaa: return;
  case 0xffffffab:
    S->dmac.vcrdma[1] = BITS(data, 0, 7);
    return;

  //DMAOR: DMA operation register
  case 0xffffffb0: return;
  case 0xffffffb1: return;
  case 0xffffffb2: return;
  case 0xffffffb3:
    S->dmac.dmaor.dme   = BIT(data, 0);
    S->dmac.dmaor.nmif &= BIT(data, 1);
    S->dmac.dmaor.ae   &= BIT(data, 2);
    S->dmac.dmaor.pr    = BIT(data, 3);
    return;

  //BCR1: bus control register 1
  case 0xffffffe0: return;
  case 0xffffffe1: return;
  case 0xffffffe2:
    S->bsc.bcr1.ahlw     = BITS(data, 0, 1);
    S->bsc.bcr1.pshr     = BIT(data, 2);
    S->bsc.bcr1.bstrom   = BIT(data, 3);
    S->bsc.bcr1.a2endian = BIT(data, 4);
    S->bsc.bcr1.master   = BIT(data, 7);
    return;
  case 0xffffffe3:
    S->bsc.bcr1.dram     = BITS(data, 0, 2);
    S->bsc.bcr1.a0lw     = BITS(data, 4, 5);
    S->bsc.bcr1.a1lw     = BITS(data, 6, 7);
    return;

  //BCR2: bus control register 2
  case 0xffffffe4: return;
  case 0xffffffe5: return;
  case 0xffffffe6: return;
  case 0xffffffe7:
    S->bsc.bcr2.a1sz = BITS(data, 2, 3);
    S->bsc.bcr2.a2sz = BITS(data, 4, 5);
    S->bsc.bcr2.a3sz = BITS(data, 6, 7);
    return;

  //WCR: wait control register 
  case 0xffffffe8: return;
  case 0xffffffe9: return;
  case 0xffffffea:
    S->bsc.wcr.iw0 = BITS(data, 0, 1);
    S->bsc.wcr.iw1 = BITS(data, 2, 3);
    S->bsc.wcr.iw2 = BITS(data, 4, 5);
    S->bsc.wcr.iw3 = BITS(data, 6, 7);
    return;
  case 0xffffffeb:
    S->bsc.wcr.w0 = BITS(data, 0, 1);
    S->bsc.wcr.w1 = BITS(data, 2, 3);
    S->bsc.wcr.w2 = BITS(data, 4, 5);
    S->bsc.wcr.w3 = BITS(data, 6, 7);
    return;

  //MCR: individual memory control register
  case 0xffffffec: return;
  case 0xffffffed: return;
  case 0xffffffee:
    S->bsc.mcr.rasd = BIT(data, 1);
    S->bsc.mcr.be   = BIT(data, 2);
    S->bsc.mcr.tras = BITS(data, 3, 4);
    S->bsc.mcr.trwl = BIT(data, 5);
    S->bsc.mcr.rcd  = BIT(data, 6);
    S->bsc.mcr.trp  = BIT(data, 7);
    return;
  case 0xffffffef:
    S->bsc.mcr.rmode      = BIT(data, 2);
    S->bsc.mcr.rfsh       = BIT(data, 3);
    IO_SET(S->bsc.mcr.amx, 0, 0, BIT(data, 4));
    IO_SET(S->bsc.mcr.amx, 1, 1, BIT(data, 5));
    S->bsc.mcr.sz         = BIT(data, 6);
    IO_SET(S->bsc.mcr.amx, 2, 2, BIT(data, 7));
    return;

  //RTCSR: refresh timer control/status register
  case 0xfffffff0: return;
  case 0xfffffff1: return;
  case 0xfffffff2: return;
  case 0xfffffff3:
    S->bsc.rtcsr.cks  = BITS(data, 3, 5);
    S->bsc.rtcsr.cmie = BIT(data, 6);
    S->bsc.rtcsr.cmf  = BIT(data, 7);
    return;

  //RTCNT: refresh timer counter
  case 0xfffffff4: return;
  case 0xfffffff5: return;
  case 0xfffffff6: return;
  case 0xfffffff7:
    S->bsc.rtcnt = BITS(data, 0, 7);
    return;

  //RTCOR: refresh tim constant register
  case 0xfffffff8: return;
  case 0xfffffff9: return;
  case 0xfffffffa: return;
  case 0xfffffffb:
    S->bsc.rtcor = BITS(data, 0, 7);
    return;

  }

}
