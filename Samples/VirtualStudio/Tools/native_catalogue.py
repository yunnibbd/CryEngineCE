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
    ('UrbanMetro','c_urm:UrbanMetroPants UrbanMetroShirt UrbanMetroShoes'))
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
    if key and key in entries[0]:
        return 'kit',entries[0][key],key
    if item.get('kind') not in ('Morphs','Appearance'):return None
    primary,other=signature(item)
    if item.get('character') and not other:return None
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
def _signatures(version):
    looks={}
    params={}
    for row in json.loads(CATALOGUE.read_text(encoding='utf-8'))['presets']:
        if row['kind']=='Clothing':
            for i,(name,_) in enumerate(KITS,1):
                if 'VaM_'+name==row['name']:looks[frozenset(row['clothing'])]=i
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
