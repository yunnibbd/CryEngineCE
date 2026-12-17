"""Prepared original component names. IDs are stable across local scene saves."""
KITS = (
    ('Alphakini','c_alk:AlphakiniBra AlphakiniPanty'),
    ('AlternateIdentity','c_ai:AIJacket AIShirt AIShoes AIPants'),
    ('Basic','c_swe:SweetTank SweetShorts'),
    ('BlackLight','c_bll:BlackLightTop BlackLightGlovesLeft BlackLightGlovesRight BlackLightPants'),
    ('Enchantress','c_dae:GeDarkElfEnchantressTopGeo DarkElfEnchantressSkirtP1 DarkElfEnchantressSkirtP2 DarkElfEnchantressPanty DarkElfEnchantressSleeves'),
    ('Fancy','c_try:TrystBra TrystPanty TrystMask TrystNecklace'),
    ('IC1','c_ic:ICThong ICBraFull'),
    ('IC2','c_ic:ICShorts ICBra'),
    ('IC3','c_ic:ICThong ICBustier'),
    ('Molten','c_mol:MoltenForearms MoltenBodysuit MoltenShins MoltenUpperArms MoltenThighs'),
    ('SantaBaby','c_sab:SantaBabyHat SantaBabyDress'),
    ('Seductress','c_sed:SeductressDress;c_har:HarliHeels'),
    ('Silky','c_sip:SilkyPjsShorts SilkyPjsCamisole'),
    ('Simple','c_bas:basicshorts basictop'),
    ('Simple2','c_bas:basicunderwear basictop'),
    ('Skullqueen','c_skq:SkullQueenPanties SkullQueenTop SkullQueenPauldronRight SkullQueenPauldronLeft'),
    ('UrbanMetro','c_urm:UrbanMetroPants UrbanMetroShirt UrbanMetroShoes'),
    ('Avery','c_ave:AverySkirt AveryTop'),
    ('Gardenparty','c_gap:GardenPartyDress'),
    ('Heatup','c_heu:HeatUpSkirtSim HeatUpPantySim HeatUpTop HeatUpCap'),
    ('Heatwave','c_sw2:SwimWear2Bottom SwimWear2Top;c_hew:HeatwaveShirtSim HeatwaveSunglasses HeatwaveHat'),
    ('LittleFlirt','c_lif:LittleFlirtTankTop LittleFlirtSkirt'),
    ('MissKringle','c_mik:MissKringleDress'),
    ('Neo_Ayane_Plain','c_neo:NeoAyaneDress NeoAyanePantie NeoAyaneStockingLeft NeoAyaneStockingRight'),
    ('SummerGirl','c_sug:SummerGirlShirt SummerGirlShorts'),
    ('Neo_Ayane_Cyber_Light','c_neo:NeoAyaneDress NeoAyanePantie NeoAyaneStockingLeft NeoAyaneStockingRight'),
    ('Neo_Ayane_SciFi_White_Clean','c_neo:NeoAyaneDress NeoAyanePantie NeoAyaneStockingLeft NeoAyaneStockingRight'),
    ('Neo_Ayane_Star_Clean','c_neo:NeoAyaneDress NeoAyanePantie NeoAyaneStockingLeft NeoAyaneStockingRight'),
)
NEW_FORMS=tuple('Ren_Candy Ren_Evey Ren_Janie Ren_Kayla Ren_Lexi Ren_Maria Ren_Mia Ren_Simone Ren_Tara Ren_Tina VaM_Adrianna VaM_Danika VaM_Gia VaM_Izarra VaM_lilith VaM_Lorraine VAM_MeiLin VAM_Monique VaM_Norma VaM_Olympia VaM_Stephanie VaM_Vianne VaM_Victoria VaM_Kori VaM_Nyssa'.split())
NEO_STYLES={'Plain':24,'Cyber Light':26,'SciFi White Clean':27,'Star Clean':28}
FORMS=('JaR_Julian_Morph','JaR_Lee_Morph','VaM_Darius_Morph','VaM_Hector_Morph','VaM_Lee_Morph',
       'VaM_Ryze_Morph','VaM_Scott_Morph','VaM_Taric_Morph','Futa_Kayla','Futa_Maria','Futa_Mia')
def components(spec):
    for part in spec.split(';'):
        bundle,meshes=part.split(':')
        for n in meshes.split():yield bundle,n

def signature(item):
    primary=tuple(sorted((k,round(float(v),7)) for k,v in item.get('channels',{}).items()
                         if k in SUPPORTED and abs(v)>1.e-7))
    other=tuple(sorted((k,round(float(v),7)) for k,v in item.get('secondary',{}).items()
                       if abs(v)>1.e-7)) if item.get('usesSecondary') else ()
    return primary,other

def prepared(item):
    """Match source components and weights, not filenames. Distinguish base alignment."""
    if not CATALOGUE.is_file():return None
    entries=_signatures(CATALOGUE.stat().st_mtime_ns)
    key=frozenset(item.get('clothing',()))
    if key:
        mapped=entries[0].get(frozenset(s.removesuffix(' Sim') for s in key))
        if mapped:
            if mapped in NEO_STYLES.values():
                mapped=NEO_STYLES.get(item.get('textile','Plain'))
                if mapped is None:return None
            return 'kit',mapped,key
    if item.get('kind') not in ('Morphs','Appearance'):return None
    path=CATALOGUE.parent/'Assets/objects/studio/forms6.json'
    if not item.get('usesSecondary') and path.is_file():
        key=tuple(sorted((k,round(float(w),7))for k,w in item.get('channels',{}).items() if w))
        row=_bank(path.stat().st_mtime_ns).get(key)
        if row:return 'form',row['id'],{k for k in item['channels'] if k not in row['missing']}
    primary,other=signature(item)
    if item.get('character') and not other and entries[1].get((primary,other))==9:return None
    if primary and (primary,other) in entries[1]:
        return 'form',entries[1][primary,other],{k for k,v in primary}
    return None

SUPPORTED={'Julian Body (JaR)','Julian Head (JaR)','Lee Body (JaR)','Lee Head (JaR)',
           'Darius 6 Body','Darius 6 Head','Gianni 6 Body','Gianni 6 Head','Hector Head',
           'Body Tone','Bodybuilder Details','Fitness Details','Fitness Size','Lee 6 Body',
           'Lee 6 Head','Ryze','Scott 6 Body','Scott 6 Head','SC_Taric','MVR_G2Female'}

from functools import lru_cache
from pathlib import Path
import json
CATALOGUE=Path(__file__).resolve().parents[3]/'solutions_cmake/virtualstudio-qa/catalogue.json'

@lru_cache(maxsize=1)
def _bank(version):
    out={}
    for row in json.loads((CATALOGUE.parent/'Assets/objects/studio/forms6.json').read_bytes()):
        if row['id']!=13+NEW_FORMS.index(row['name']):raise ValueError('形态编号与构建清单不符')
        key=tuple(sorted((n,round(float(w),7))for n,w in row['signature'] if w))
        if key in out:raise ValueError('形态签名重复')
        out[key]=row
    return out

@lru_cache(maxsize=1)
def _signatures(version):
    looks={}
    params={}
    for row in json.loads(CATALOGUE.read_text(encoding='utf-8'))['presets']:
        if row['kind']=='Clothing':
            for i,(name,_) in enumerate(KITS,1):
                if 'VaM_'+name==row['name']:looks[frozenset(ref.removesuffix(' Sim') for ref in row['clothing'])]=i
        if row['kind']=='Morphs' and row['name'] in FORMS:
            primary,other=signature(row)
            index=FORMS.index(row['name'])+1
            if index>8:
                # ID 9 belongs to existing V4 scenes with no source signature.
                params[primary,()]=9
                if not other:continue
                index+=1
            if (primary,other) in params:raise ValueError('预设形态签名重复')
            params[primary,other]=index
    return looks,params
