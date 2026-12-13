"""Audited release selectors; raw ranges preserve the existing patch ABI.

Mode thresholds use float32 UI*0.01, matching shared edit handlers, then the
comparisons in the DSP. Do not infer discrete controls from small max alone.
"""
import struct

def f32(v): return struct.unpack('<f',struct.pack('<f',v))[0]
def normalized(raw): return f32(raw*f32(.01))
def ladder(raw,limits): return sum(normalized(raw)>=f32(x) for x in limits)
def groups(labels, classify, maximum=100):
    result=[]
    for raw in range(maximum+1):
        label=labels[classify(raw)]
        if not result or result[-1]['label']!=label:
            result.append({'label':label,'from':raw,'to':raw,'value':raw})
        else: result[-1]['to']=raw
    for g in result: g['value']=(g['from']+g['to'])//2
    return result

def _sform_mode(r): return r if 0 <= r <= 54 else 54
_SFORM_NOTES=['1/16','1/8T','1/16.','1/8','1/4T','1/8.','1/4','1/4.']+[f'1/4x{m}' for m in range(2,21)]
def _sform_rate(r):
    # sForm Rate knob 0..99 -> 0.1 .. 10.0 Hz in 0.1 Hz steps (sform.c: 0.1*(r+1));
    # 100..126 -> the stock delays' note values (the pedal shows note glyphs).
    if r>=100: return _SFORM_NOTES[r-100]
    return f'{(r+1)/10:.1f}'

_NOTE_NAMES=['C','C#','D','D#','E','F','F#','G','G#','A','A#','B']
def _sform_note(r):
    # sForm Note knob (1.7m, max 91): 0 Off, 1..84 = C0..B6 (MIDI 12..95),
    # 85..91 = in-48 in-36 in-24 in-12 in in+12 in+24 (LFO A from IN L, B from IN R).
    sfx=['-48','-36','-24','-12','','+12','+24']
    if r==0: return 'Off'
    if 92 <= r <= 97:
        names = ['p-48','p-36','p-24','p-12','poly','p+12']
        return names[r-92]
    if r==98: return 'invS'
    if r==99: return 'invM'
    if r==100: return 'invF'
    if r>=85: return 'in'+sfx[r-85]
    return f'{_NOTE_NAMES[(r-1)%12]}{(r-1)//12}'

SFORM_LABELS={'Rate':[_sform_rate(r) for r in range(127)],'Note':[_sform_note(r) for r in range(101)]}

SELECTORS={
 'Tonic':{
   'Mode':groups(['Decim','Crush','FM','Ring'],lambda r:ladder(r,[.25,.5,.75])),
   'Order':groups(['Fwd','Rev'],lambda r:ladder(r,[.5])),
 },
 'Rooms6':{'Mode':groups(['Room','Digit','Peak','Gate','Wave','Gong'],lambda r:r,5)},
 'Rooms':{'Mode':groups(['Room','Digit','Peak','Gate','Wave','Gong'],lambda r:min(5,int(f32(normalized(r)*f32(5.999)))))},
 'Spool':{'Div':groups(['1/16','1/8T','1/8','1/8.','1/4','1/4.'],lambda r:ladder(r,[.16666667,.33333334,.5,.6666667,.8333333]))},
 'Hydra':{'Div':groups(['Grain','1/32','1/16T','1/16','1/8T','1/8','1/8.','1/4'],lambda r:ladder(r,[.0625,.1875,.3125,.4375,.5625,.6875,.8125]))},
 'Spiral':{'Div':groups(['1/32','1/16T','1/16','1/8T','1/8','1/8.','1/4','1/4.'],lambda r:ladder(r,[.125,.25,.375,.5,.625,.75,.875]))},
 'Rewire':{'Route':groups(['BDRCS','SCRDB','DSBCR','RCSBD','SBRDC'],lambda r:ladder(r,[.2,.4,.6,.8]))},
 'Stasis':{'Capture':groups(['Stomp','Release','Hold'],lambda r:r,2)},
 'XDuck':{
   # Type: gain curve x output placement. All Duck, then Gate, then Tex
   # (user order 2026-10-22). Placement: plain / Pan / St / StPan / Xfade.
   'Type':groups(['Duck','D.Pan','D.St','D.StP','D.Xfd','Gate','G.Pan','G.St','G.StP','G.Xfd','Tex','T.Pan','T.St','T.StP','T.Xfd'],lambda r:r,14),
   'Route':groups(['X','R>L','R<L','KeyR','KeyL','T.LFO','LFO A','LFO B'],lambda r:r,7),
   'Freq':groups(['Full','40','60','100','150','230','360','570','880','1.4k','2.1k','3.3k','5.1k','8k'],lambda r:r,13),
 },
 'sForm':{
   # Rate and Note labels are computed in sform.c (ZDL_GetLabel_1/_8): as
   # if-chains they cost ~9 KB; SFORM_LABELS below is for previews/tests.
   'Mult':groups(['x.01','x.02','x.05','x0.1','x0.2','x0.5','x1','x2','x5','x10','x20','x50','x100'],lambda r:r,12),
   'Wave':groups(['Sine','Tri','SawUp','SawDn','Squar','S&H','Drift'],lambda r:r,6),
    # Mode labels are computed in sform.c (ZDL_GetLabel_6):
    # 55 if-chain strings cost ~5 KB in the ZDL.
 },
 'Vocowder':{
   'Bands':groups(['4','6','8','10','12','16','20','24','32','40','48','64','80'],lambda r:r,12),
   'NType':groups(['White','Pink','Brown','Green','Blue','Crush','Freez','FrzL','FRev'],lambda r:r,8),
   # Level / LoCut / HiCut / Out / Gain labels are computed in vocowder.c (ZDL_GetLabel_1 / _3 / _4 / _7 / _8).
 },
 'SheepTone':{
   'Dir':groups(['Up','Down'],lambda r:r,1),
   'Taps':groups(['2','3','4'],lambda r:r,2),
   # Rate / Fb / Tone / Level / TMin labels are computed in endless.c (ZDL_GetLabel_0 / _1 / _3 / _4 / _7):
   # 103 Rate strings as a selector cost ~6 KB of relocations.
 },
 'LinkPrb':{
   'Mode':groups(['Check','Send','Recv'],lambda r:r,2),
 },
 'FrogHM5':{
   'Mode':groups(['Gtr','Duo','Solo','GtrLR'],lambda r:r,3),
   'Voice':groups(['3Up','5Up','3+5','3Dn','3U3D','5U3D','8Dn','8Up','8U8D','Trd8','Choir','Dbl'],lambda r:r,11),
   'Key':groups(['Auto', 'C', 'C#', 'D', 'D#', 'E', 'F', 'F#', 'G', 'G#', 'A', 'A#', 'B', 'Cm', 'C#m', 'Dm', 'D#m', 'Em', 'Fm', 'F#m', 'Gm', 'G#m', 'Am', 'A#m', 'Bm', 'Chrom'],lambda r:r,25),
   # Tune / Level labels are computed in froghm5.c (ZDL_GetLabel_4 / _8).
 },
 'XProbe':{
   'Src':groups(['FxL','FxR','RawL','RawR','Mute','Pass'],lambda r:r,5),
   'Dest':groups(['Both','L','R'],lambda r:r,2),
 },
 'RndmFLTR':{
   'Type':groups(['HPF','BPF','LPF'],lambda r:r,2),
   'Chara':groups(['2Pole','4Pole'],lambda r:r,1),
 },
 'Pi':{
   'Mode':groups(['Res','FM','Crush'],lambda r:r,2),
   'Src':groups(['T.LFO','LFOA','LFOB','Own'],lambda r:r,3),
   'Ratio':groups([('x%.2f'%(0.5+0.05*r)) for r in range(41)],lambda r:r,40),
   'Freq':groups([('%.0f'%(40.0*(50.0**(r/100.0)))) for r in range(101)],lambda r:r,100),
 },
 'DuckJr':{
   # Sources from sForm's memory box (duckjr.c): "-" = upside down (1 - x).
   # Single source since 0.2m: Src2 / Src3 / Mix are gone from the manifest.
   'Src1':groups(['Tmp','Tmp-','A','A-','B','B-','EnvL','EnvR'],lambda r:r,7),
 },
 'ExprPedal':{
   'Slot':groups(['Slot%d'%i for i in range(1,7)],lambda r:r,5),
   'Param':groups(['Knob%d'%(i+1) for i in range(9)],lambda r:r,8),
   'Curve':groups(['Lin','Log','RLog','S','rS','Exp','rExp'],lambda r:r,6),
 },
}
def attach_selectors(effect):
    for p in effect['params']:
        choices=SELECTORS.get(effect['name'],{}).get(p['name'])
        if choices and choices[-1]['to']==p['max']:
            p['choices']=choices
    return effect

def pedal_label(label):
    return {'Release':'Rels', 'Stomp':'Stmp'}.get(label,label)

def pedal_label_c(manifest):
    """Stock GetString ABI: A4=integer value, B4=destination; return length.

    Values use at most five ASCII chars to fit a pedal column; the copy is
    bounded to the stock eight-byte string buffer. Enabled for release builds
    after the Stasis hardware confirmation.
    """
    import json
    lines=[]
    for i,p in enumerate(manifest['params']):
        choices=SELECTORS.get(manifest['effect_name'],{}).get(p['name'])
        if not choices: continue
        if choices[-1]['to']!=p['max']: raise ValueError('selector range mismatch')
        lines += [f'int ZDL_GetLabel_{i}(unsigned int value, char *out) {{',
                  '    const char *s; int i;']
        for j,c in enumerate(choices):
            label=pedal_label(c['label'])
            assert len(label.encode('ascii'))<=5
            if len(choices)==1:
                lines.append(f'    s = {json.dumps(label)};')
                continue
            if j==len(choices)-1: prefix='else'
            else: prefix=('if' if j==0 else 'else if')+f' (value <= {c["to"]}u)'
            lines.append(f'    {prefix} s = {json.dumps(label)};')
        lines += ['    for (i=0; i<7; ++i) { out[i]=s[i]; if (!s[i]) return i; }',
                  '    out[7]=0; return 7;', '}']
    return '\n'.join(lines)
