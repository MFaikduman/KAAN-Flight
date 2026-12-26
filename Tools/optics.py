import unreal as u
from pathlib import Path
import json
P=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))/'Import'
DIR='/Game/Flight'
lib=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
mel=u.MaterialEditingLibrary
lib.make_directory(DIR)
def load(n):
 o=lib.load_asset(DIR+'/'+n)
 if not o:raise ValueError('missing '+n)
 return o
def ex(cls,x,y,**kw):
 o=mel.create_material_expression(m,getattr(u,'MaterialExpression'+cls),x,y)
 for k,v in kw.items():o.set_editor_property(k,v)
 return o
def emit(a,k,out=''):
 if not mel.connect_material_property(a,out,getattr(u.MaterialProperty,'MP_'+k)): raise ValueError(k)
def link(a,b,p,out=''):
 if not mel.connect_material_expressions(a,out,b,p):raise ValueError(str(a)+str(b)+p)
def mul(a,b,x,y,channel=''):
 c=ex('Multiply',x,y);link(a,c,'A',channel);link(b,c,'B');return c
def vec(v,x,y):return ex('Constant3Vector',x,y,constant=u.LinearColor(*v[:3],1))
def scalar(v,x,y):return ex('Constant',x,y,r=float(v))
def start(name):
 global m
 if lib.does_asset_exist(DIR+'/'+name):
  m=load(name);mel.delete_all_material_expressions(m)
 else:m=tools.create_asset(name,DIR,u.Material,u.MaterialFactoryNew())
 m.set_editor_property('two_sided',True)
def done():
 mel.recompile_material(m);lib.save_loaded_asset(m,False)
def custom(code,pins,out):
 a=ex("Custom",-440,-100,code=code,description="Highland",output_type=out)
 ins=[]
 for label in pins:
  b=u.CustomInput();b.set_editor_property('input_name',label);ins.append(b)
 a.set_editor_property("inputs",ins)
 for k,v in pins.items():link(v,a,k)
 return a
start("CabinOptics")
m.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT)
m.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
def vector(name,row):
 return ex('VectorParameter',-1200,row,parameter_name=name,default_value=u.LinearColor(.4,.4,.4,1))
def value(name,row):
 return ex('ScalarParameter',-1200,row,parameter_name=name,default_value=0.)
pins=dict(EyeRay=ex('CameraVectorWS',-1300,-940),NormalIn=ex('PixelNormalWS',-1300,-730),ForwardAxis=vector('ForwardAxis',-500),SideAxis=vector('SideAxis',-300),SunRay=vector('SunRay',-100),Wetness=value('Wetness',70),DriftTime=value('DriftTime',230),GoldLight=value('GoldLight',390),ScreenTex=ex('TextureObjectParameter',-1300,580,parameter_name='Mirror',texture=lib.load_asset('/Engine/EngineResources/DefaultTexture.DefaultTexture'),sampler_type=u.MaterialSamplerType.SAMPLERTYPE_COLOR))
pins['Slip']=value('Slip',815)
pins['Stream']=value('Stream',980)
pins['NightGlass']=value('NightGlass',1170)
pins['OriginCm']=vector('OriginCm',1390)
pins['Surface']=ex('WorldPosition',-1770,1520)
pins['Dust']=ex('TextureObject',-1650,1790,texture=load('Runoff'),sampler_type=u.MaterialSamplerType.SAMPLERTYPE_MASKS)
# Use the same surface coordinates and slip for both water highlights and scene distortion.
wet="""
float3 X=normalize(ForwardAxis.rgb),Y=normalize(SideAxis.rgb),Z=cross(X,Y);
float3 d=Surface-OriginCm.rgb;
float3 local=float3(dot(d,X),dot(d,Y),dot(d,Z));
float2 p=float2(local.y,local.z-.55*(local.x-580.))*.010;
float2 warp=0;
float drop=0, shine=0;
if(Wetness>.0005){
 [unroll] for(int k=0;k<2;k++){
  float2 layer=p;
  layer.x=(layer.x-Slip*layer.y)*(1.-.135*Stream*clamp(layer.y,0.,1.8));
  layer*=float2(43.+34.*k,34.+19.*k);
  float col=floor(layer.x);
  float seed=frac(sin(col*23.81+1.8*k)*1397.9);
  layer.y-=DriftTime*(.57+.68*seed)*(1.+k*.36);
  float2 cell=floor(layer);
  float jitter=frac(sin(dot(cell,float2(97.43,23.725)))*7234.3);
  float2 q=frac(layer)-float2(.2+.6*seed,.61);
  q.x+=.023*sin(9*q.y+17*seed);
  float r=.097+.119*jitter;
  float2 lens=q*float2(1.,1.36-.72*Stream)/r;
  float radius=length(lens);
  float mask=smoothstep(.36,.81,jitter)*(1.-smoothstep(.71,1.,radius));
  float trail=(1.-smoothstep(.006,.037,abs(q.x)))*smoothstep(-.6,-.19,q.y)*(1.-smoothstep(-.14,.01,q.y))*Stream*smoothstep(.5,.92,jitter);
  warp+=float2(lens.x,-lens.y)*mask+float2(q.x*8.,.06)*trail;
  shine+=mask*pow(saturate(.55+dot(lens,float2(-.49,.64))),6.);
  drop+=mask+.52*trail;
 }
}
drop=saturate(drop*Wetness);
"""
code=wet+"""
float3 V=normalize(EyeRay),N=normalize(NormalIn);
float3 D=float3(dot(-V,X),dot(-V,Y),dot(-V,Z));
float3 R=reflect(-V,N);
float3 refl=float3(dot(R,X),dot(R,Y),dot(R,Z));
float cosI=saturate(abs(dot(N,V)));
float fresnel=.036+.964*pow(1.-cosI,5.);
float2 dirtUV=float2(local.y+.17*local.x,.43*local.x+local.z)*.0076;
float3 grain=Texture2DSample(Dust,DustSampler,dirtUV).rgb-.5;
float3 streak=Texture2DSample(Dust,DustSampler,dirtUV.yx*float2(.135,1.56)).rgb-.5;
float edge=pow(1.-cosI,2.25);
float facing=saturate(dot(-V,normalize(SunRay.rgb)));
float glint=saturate(dot(R,normalize(SunRay.rgb)));
float halo=(pow(glint,110.)*1.17+pow(glint,776.)*3.61)*(1.-NightGlass);
float scatter=pow(facing,13.)*(1.-NightGlass);
float mist=scatter*(.31+.6*grain.r+.37*streak.g);
float3 coating=lerp(float3(.063,.135,.152),float3(.197,.128,.078),GoldLight);
float dry=1.-saturate(Wetness);
float3 film=coating*(.38+.73*edge+.18*grain.b);
// Reproject the dark dashboard and its highlights into the curved inner pane.
float2 mirror=float2(D.y+.085*refl.y,D.z-.34*D.y*D.y+.067*refl.z);
float rim=abs(mirror.y+.044+.027*cos(mirror.x*8.));
float shelf=(1.-smoothstep(.012,.062,rim))*smoothstep(.22,.66,abs(mirror.x));
float edgeGlint=exp(-rim*112.)*smoothstep(.19,.51,abs(mirror.x));
float dust=pow(saturate(grain.b+.34*streak.g+.19),5.)*pow(facing,3.);
float skyEdge=smoothstep(.2,.85,abs(D.y))*(.28+.72*smoothstep(-.18,.31,refl.z));
film+=dry*(float3(.22,.287,.37)*skyEdge+float3(.91,.77,.51)*dust*.38+
 float3(.35,.398,.409)*(.24*shelf+.55*edgeGlint));
float t=(595.-local.x)/(abs(refl.x)<.001?.001:refl.x);
float3 hit=local+refl*clamp(t,-190.,190.);
float2 uv=float2(.5+hit.y/62.4,1.-(hit.z-16.2)/20.2);
float gate=smoothstep(.0,.14,min(min(uv.x,uv.y),min(1.-uv.x,1.-uv.y)))*step(.01,t)*step(t,181.);
float2 onscreen=saturate(uv+.0014*grain.rg);
float3 display=Texture2DSample(ScreenTex,ScreenTexSampler,onscreen).rgb;
display+=.38*Texture2DSample(ScreenTex,ScreenTexSampler,saturate(onscreen+float2(.003,.014))).rgb;
float3 panel=min(display,1.)*gate*(.38+.38*edge);
// A defocused secondary image reflected by the second canopy interface.
// Keep it below the readability threshold of the primary instruments.
float2 ghost=float2(.49-1.01*D.y+.068*refl.y,.38+1.21*D.z+.26*abs(D.y)+.124*refl.z);
float falloff=saturate(min(min(ghost.x,ghost.y),min(1.-ghost.x,1.-ghost.y))*8.);
falloff*=smoothstep(.48,.86,D.x)*smoothstep(-.13,.135,D.z+.25*abs(D.y));
float3 secondary=0.;
[unroll] for(int i=-2;i<=2;i++){
 float2 o=float2(.0034*i,.0095*i);
 secondary+=Texture2DSample(ScreenTex,ScreenTexSampler,saturate(ghost+o)).rgb;
}
panel+=min(secondary*.2,1.)*falloff*float3(.38,.429,.48)*(.35+.65*dry);
float scratches=smoothstep(.21,.45,streak.g+.24*grain.b)*scatter;
film+=float3(.18,.147,.111)*scratches;
float alpha=.032+.218*fresnel+.081*edge+.025*gate+.029*falloff+.106*drop+.043*mist+dry*(.032*falloff+.048*shelf+.046*skyEdge);
float3 tint=film+float3(1.,.864,.675)*(halo+.55*mist)+panel+float3(.48,.63,.71)*(shine*Wetness+.12*drop);
return float4(max(0.,tint)*(1.-.8*NightGlass),saturate(alpha));
"""
options=[k for k in dir(u.RefractionMode) if k.startswith("RM_") and 'OFFSET' in k and 'PIXEL' not in k]
m.set_editor_property('refraction_method',getattr(u.RefractionMode,options[0]))
refr=custom(wet+"""
float edge=saturate(abs(p.x)*1.75);
return .0042*warp*Wetness+float2(p.x,.29*(p.y-.6))*(edge*edge*.00087);
""",{k:pins[k] for k in ['ForwardAxis','SideAxis','Surface','OriginCm','Slip','Wetness','DriftTime','Stream']},u.CustomMaterialOutputType.CMOT_FLOAT2)
emit(refr,'REFRACTION')
a=custom(code,pins,u.CustomMaterialOutputType.CMOT_FLOAT4)
rgb=ex('ComponentMask',-245,-375,r=True,g=True,b=True,a=False)
alpha=ex('ComponentMask',-205,48,r=False,g=False,b=False,a=True)
link(a,rgb,'');link(a,alpha,'');emit(rgb,'EMISSIVE_COLOR');emit(alpha,'OPACITY')
done()
u.log('CABIN_GLASS_OK')
