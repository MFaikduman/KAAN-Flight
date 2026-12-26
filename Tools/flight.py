"""120 Hz JSBSim visual flight model, adapted from the project's V10 flight.mjs.
Only communicates over the parent process' private pipes."""
from pathlib import Path
import os,sys,math
from math import sin,cos,atan2,hypot,sqrt,tan,log1p,pi
here=Path(__file__).resolve().parent
sys.path.insert(0,str(here/'Runtime'))
os.environ['JSBSIM_DEBUG']='0'
import jsbsim
def clamp(a,l=0,h=1):return max(l,min(h,a))
def smooth(a):a=clamp(a);return a*a*(3-2*a)
def short(a):return atan2(sin(a),cos(a))
dt=1/120
class Flight:
 def __init__(self):
  f=self.f=jsbsim.FGFDMExec(str(Path(jsbsim.__file__).parent))
  f.set_debug_level(0)
  f.set_aircraft_path(str(here))
  if not f.load_model('Flight'):
   raise RuntimeError("Cannot load aircraft")
  f.set_dt(dt)
  for key,val in {'lat-gc-deg':0,'long-gc-deg':0,'h-agl-ft':2.487/.3048,'psi-true-deg':0,'phi-deg':0,'theta-deg':0,'u-fps':0,'v-fps':0,'w-fps':0}.items():f['ic/'+key]=val
  if not f.run_ic():raise RuntimeError("IC")
  self.valley='--valley' in sys.argv
  self.auto=self.taxi=True
  self.arc=0
  self.trim_path=0.
  self.inverted=False
  self.elapsed=0.
  self.origin=0.
  self.rot=self.ever=self.retract=False
  self.stop=self.power=self.throttle=self.gear=self.time=self.fail=self.spin=0
  self.ail=self.tail=self.rud=0.
  self.flap=self.load=1.
  self.surfaces=[0.,0.,0.,0.,0.,0.,.64,.64,.51,.51]
  self.brake=self.roll_in=self.pitch_in=self.yaw_in=0.
  self.weather=[4,-10,1.3,1.01,0]
  self.storm=False
  self.surface_speed=[0.]*10
  self.run(0,0,0,0,0,0,0)
 def cruise(self,metres=12192.,north=452.):
  # Airborne game start, with no teleport during an active flight.
  f=self.f
  for key,val in {'h-agl-ft':metres/.3048,'u-fps':north/.3048,'w-fps':0.,'theta-deg':0.}.items():f['ic/'+key]=val
  if not f.run_ic():raise RuntimeError("cruise IC")
  self.auto=self.taxi=False
  self.ever=self.retract=self.rot=True
  self.gear=self.throttle=self.power=1.
  self.flap=0.
  self.surfaces=[0.]*10
  self.time=292.
  return self.run(0,0,0,0,0,0,0)
 def run(self,steps,gas,turn,pull,yaw,brake,w):
  f=self.f
  commands=turn,pull,yaw
  for n in range(max(1,steps)):
   if steps and not self.fail:
    # Input shaping is evaluated on the 120 Hz clock, also for digital controls.
    aim=(0.,0.,0.) if self.auto else commands
    self.roll_in+=(aim[0]-self.roll_in)*dt*10
    self.pitch_in+=(aim[1]-self.pitch_in)*dt*7
    self.yaw_in+=(aim[2]-self.yaw_in)*dt*8
   turn,pull,yaw=self.roll_in,self.pitch_in,self.yaw_in
   a,b,y=f['attitude/theta-rad'],f['attitude/phi-rad'],short(f['attitude/psi-rad'])
   h=f['position/h-agl-ft']*.3048
   z=f['position/lat-gc-rad']*6378137-170
   x=short(f['position/long-gc-rad'])*6378137
   vn,ve,up=f['velocities/v-north-fps']*.3048,f['velocities/v-east-fps']*.3048,-f['velocities/v-down-fps']*.3048
   p,q,r=[f['velocities/'+k+'-rad_sec'] for k in 'pqr']
   ca,sa,cb,sb,cy,sy=cos(a),sin(a),cos(b),sin(b),cos(y),sin(y)
   floor=(2.486*ca+2.36*max(0,sa))*cb
   alt=max(0,h-floor)
   ground=alt<.06 and not self.retract
   target=[(4,-10,1.3,1.01,0),(8,-52,3.7,.97,0),(6,32,2.8,1.01,1),(1.8,5,.6,1.04,.32)][w]
   if steps and not self.fail:self.weather=[i+(j-i)*dt*.35 for i,j in zip(self.weather,target)]
   ws,wd,gain,den,wet=self.weather
   t=self.time
   # Same drifting cloud envelope used by the rendering camera, at aircraft position.
   base=530 if w==2 else 750 if w==3 else 1640 if self.valley else 490
   depth=1750 if w==2 else 1390
   dy=x-5.2*t
   cells=.26+.74*smooth((sin(z*.005)+.43*sin(dy*.016+z*.011)+.68)/1.03)
   cloud=cells*smooth((alt-base+78)/183)*(1-smooth((alt-base-depth+250)/302))
   valley=smooth((z-4200)/2800)*(1-smooth((alt-130)/1260))
   gustiness=cloud*(.68+.53*wet)+valley*.48+float(self.storm)*smooth(alt/135)*(1-smooth((alt-1990)/1050))*1.44
   gust=.55*sin(.79*t+.001*z)+.31*sin(t*2.3+.004*x)+.14*sin(t*6)
   gust+=gustiness*(.21*sin(z*.019+.94*t)+.16*cos(x*.034-z*.041+.71*t))
   wind=(ws+gain*gust)*(1+.14*log1p(alt/12))*smooth((z+144)/16)
   dr=(wd+gust*9)*pi/180
   vert=(.72*sin(t*1.21)+.24*cos(t*3.8)+.11*sin(t*9.1))*gain*.47*smooth(alt/22)
   vert+=gustiness*(.78*sin(.013*z+dy*.006)+.44*sin(.037*z+t*.67)+.21*cos(.068*z+.54*t))
   forward,lat=vn*cy+ve*sy,ve*cy-vn*sy
   af=forward+wind*cos(dr-y)
   side=lat+wind*sin(dr-y)
   au,ad=af*ca+(up-vert)*sa,af*sa-(up-vert)*ca
   av,aw=side*cb+ad*sb,ad*cb-side*sb
   vt=hypot(au,av,aw)
   alpha=clamp(atan2(aw,max(au,3)),-.48,.48)
   rho=f['atmosphere/rho-slugs_ft3']*515.379*den
   ias=vt*sqrt(rho/1.225)
   mach=vt/sqrt(1.4*287.05*f["atmosphere/T-R"]/1.8)
   if not steps or self.fail:break
   self.time+=dt
   braking=brake
   if self.arc and (self.auto or brake or not self.retract):
    self.arc=0
   if self.arc:
    self.elapsed+=dt
    if self.elapsed>max(23.,vt*.062) or (self.arc==2 and vt<77):self.arc=3
    if self.elapsed>29:self.arc=0
   if self.auto:
    if self.taxi:
     speed=min(10.4,sqrt(max(0,2.6*(-24-z))))
     self.throttle=clamp(.018+.09*(speed-forward),0,.38)
     if forward>speed+.48 or z>=-24:braking=True;self.throttle=0
     if z>-26 and hypot(vn,ve)<.34:
      self.stop+=dt;braking=True;self.throttle=0
      if self.stop>2.35:self.taxi=False
    else:
     self.throttle=clamp(.62+(218-ias)*.016,.45,1.) if alt>110 else 1
     if ias*1.94384>161 or self.ever:self.rot=True
     pull=((6.4 if alt>150 else 14)/16) if self.rot else 0
    if brake:self.throttle=0
   else:
    self.throttle=clamp(self.throttle+gas*dt*.45)
    if z>=-24:self.taxi=False
    if self.arc:self.throttle=1.
   self.brake+=clamp(float(brake and alt>2 and not self.auto)-self.brake,-dt*1.55,dt*1.21)
   self.power+=(self.throttle-self.power)*dt*(1.25 if self.throttle>self.power else 2.7)
   if self.ever and alt>16 and self.auto:self.retract=True
   self.gear=clamp(self.gear+(1 if self.retract else -1)*dt/2.4)
   self.spin+=forward*dt*(1-self.gear)
   # All values below are game tuning, not manufacturer control laws.
   # Normalized positions feed both the visual actuators and the lift model.
   schedule=(1-self.gear)*(1-smooth((ias-88)/52))
   self.flap+=clamp(schedule-self.flap,-dt*.32,dt*.32)
   flap=self.flap
   cl=clamp(4.78*(alpha+.038+.047*flap),-1.1,1.46)*(1-.54*smooth((abs(alpha)-.31)/.15))
   dyn=.5*rho*vt*vt*69
   # Game-only transonic hump. Falloff and high-speed drag are tuned to the
   # published 40,000 ft design point, not KAAN propulsion or flight-test data.
   wave=smooth((mach-.78)/.26)*(.015-.009*smooth((mach-1.04)/.39))
   parasite=.029-.002*smooth((mach-.78)/.44)+wave+.002*smooth((mach-1.8)/.09)
   lift=dyn*cl
   drag=dyn*(parasite+.02*(1-self.gear)+.018*flap+.078*cl*cl+.096*self.brake+.005*abs(self.ail))
   boost=smooth((self.power-.8)/.2)
   lapse=clamp(rho/1.2,.025,1.04)
   dry=self.power*91000*lapse
   reheat=boost*(43500+139000*smooth((alt-65)/115))*lapse**.61
   thrust=(dry+reheat)*(1.-.46*smooth((mach-1.777)/.145))
   m=20700
   fx,fy,fz=thrust-drag*cos(alpha)+lift*sin(alpha),-dyn*.68*av/max(vt,5),-lift*cos(alpha)-drag*sin(alpha)
   self.load+=dt*7*((1 if ground else -fz/(m*9.81))-self.load)
   align=clamp(-.015*x-.065*ve,-.12,.12)
   groundturn=clamp(4*short(align-y),-.24,.24) if self.auto else turn*min(forward*.08,.46,3.45/max(1,forward))
   if self.gear<.1 and h<floor+.12:
    weight=m*clamp(9.8+(floor-h)*460-34*(up-2.36*max(q,0))+(fz*ca*cb-fx*sa-fy*ca*sb)/m,0,34)
    friction=min(weight*(.63-.24*wet if braking else .017+.005*wet),abs(forward)*m*45)*math.copysign(1,forward)
    lateral=clamp(-lat*m*12+forward*m*r,-weight*.66,weight*.66)
    fx+=-weight*sa-friction*ca;fy+=-weight*ca*sb+lateral*cb-friction*sa*sb;fz+=-weight*ca*cb-lateral*sb-friction*sa*cb
   fly=smooth(alt/1.35)
   bank=(clamp(-x*.0009-ve*.016,-.18,.18) if self.auto else turn*(.47+.91*smooth((ias-36)/85)))*fly
   trim=(.034 if self.auto else clamp(m*9.81/(max(dyn,60000)*4.78*max(.48,cb))-.038-.047*flap,.003,.14)) if self.ever else 0
   pitch=0 if ground and pull<0 else pull*(.27 if pull<0 else .279)*smooth((ias-42)/31)+trim
   if self.valley and self.auto and z>2100:
    # A gentle sightseeing route. Manual control still bypasses the autopilot.
    goal=294+39*sin((z-4700)/2800)
    pitch=trim+clamp((goal-alt)*.0019-.0024*up,-.11,.16)
    center=215*sin((z-6000)/1920)
    vel=215/1920*cos((z-6000)/1920)*vn
    bank=clamp((center-x)*.00195+(vel-ve)*.024-.22*sin((z-6000)/1920),-.48,.48)
   if not self.auto:
    # Gradual loss of nose authority at high angle of attack, with small gust response.
    pitch-=fly*.14*smooth((alpha-.205)/.16)
    pitch+=fly*.0017*vert
    bank+=fly*.0016*gain*gust
   yr=(1-fly)*groundturn+fly*(9.81*tan(clamp(b,-1.1,1.1))/max(55,vt)+av*.006+(0 if self.auto else yaw)*.185)
   # Manual pitch targets are limited by airspeed and angle of attack.
   if self.auto or not self.ever or self.arc:self.trim_path=0.
   if not self.auto and self.ever:
    energy=smooth((ias-85)/102)
    lift_margin=smooth((ias-65)/45)
    room=smooth((alt-3)/50)
    # Trim to a near-level flight path with neutral keys. Air-relative
    # incidence and roll compensation vary continuously with lift demand.
    neutral=clamp(m*9.81*ca/(max(60000,dyn)*4.78*max(.33,cb))-.038-.047*flap,-.052,.14)
    effort=.56*pull+.44*pull**3
    aim=effort*(.83 if pull<0 else 1.39)*(.39+.61*energy)
    self.trim_path+=(aim-self.trim_path)*dt*(2.75 if abs(pull)>.02 else 1.64)
    target=neutral+self.trim_path*(.24+.76*lift_margin)+.0014*vert
    target-=.42*smooth((alpha-.19)/.18)
    pitch+=(target-pitch)*room
    yr=9.81*tan(clamp(b,-1.30,1.30))/max(60,vt)+av*.004+yaw*.105
   # Roll right -> left trailing edge down, right up. Nose up -> both tails up.
   # Keep the damping term separate from the actuator demand.
   demand=clamp((bank-b)*(1.85+.46*smooth((ias-55)/55)),-1.75,1.75)
   qref=clamp((pitch-a)*2.25,-.32,.32)*cb+yr*ca*sb
   rref=yr*ca*cb
   if not self.auto and self.ever and alt>6:
    # Body rates avoid multiplying yaw by a near-vertical Euler singularity.
    da=clamp((pitch-a)*1.47,-.45,.53)
    if abs(pull)<.025 and a>pitch:da=max(da,-17./max(100.,vt))
    da=min(da,70/max(100,vt)-max(0,self.load-7.6)*.11,.48-2.3*max(0,alpha-.135))
    da=max(da,-34/max(135,vt)+max(0,-self.load-2.2)*.07,-.43+2.1*max(0,-alpha-.11))
    demand=clamp((bank-b)*1.88,-1.87,1.87)-yr*sa
    # Pulling in a bank tightens the turn. Blend out as lift authority fades.
    yr+=clamp(da,-.08,.23)*sb*energy*room
    qref=da*cb+yr*ca*sb
    rref=yr*ca*cb-da*sb
    if self.arc==1:
     # Accelerate and establish wings level before the half loop.
     demand=clamp(-b*2.5,-2.1,2.1)
     qref=clamp((.065-a)*1.8,-.16,.32)
     rref=.005*av
     if vt>210 and abs(b)<.07 and abs(a)<.14:
      self.origin=y;self.inverted=False;self.arc=2
    elif self.arc==2:
     # Fly through vertical in body coordinates, then roll upright.
     if ca<.22:self.inverted=True
     demand=0
     if abs(ca)>.32:
      demand=clamp(-1.7*short(b-(pi if self.inverted else 0)),-.54,.54)
     qref=clamp(57/max(95,vt)-max(0,alpha-.131)*2.7,.08,.44)
     rref=clamp(.006*av,-.036,.036)
     if self.inverted and a<.29:self.arc=3
    elif self.arc==3:
     demand=clamp(-b*3,-2.55,2.55)
     da=clamp((.096-a)*1.75,-.34,.34)
     qref=da*cb;rref=-da*sb+.004*av
     if abs(b)<.045 and abs(a)<.155 and abs(p)<.18:self.arc=0
   def servo(pos,cmd,rate):
    return pos+clamp((clamp(cmd,-1,1)-pos)*dt*14,-dt*rate,dt*rate)
   self.ail=servo(self.ail,clamp((demand-p)*1.1,-1,1)*fly+(0 if self.auto else turn)*(1-fly),3.5)
   self.tail=servo(self.tail,(qref-q)*2.5+.31*alpha*fly+(1-fly)*pull*.42,3.1)
   self.rud=servo(self.rud,(rref-r)*4,3.4)
   # Visual control mixer. The primary servo demand is shared with the physics.
   # Index pairs are left and right; each hinge keeps its signed GLB axis.
   fast=smooth((ias-105)/129)
   roll=self.ail*(1-.37*fast)*fly
   pitch_dem=self.tail*(1-.23*fast)
   mix=(.255-.075*fast)*roll
   droop=self.flap*.14+fly*.045*smooth((alpha-.045)/.16)*(1-.65*fast)
   slat=max(.51*self.flap,.79*smooth((alpha-.048)/.219)*(1-.31*fast))
   yaw_dem=self.rud*(1-.36*fast)+.052*roll
   targets=(roll*(.72 if roll>0 else 1)+droop,roll*(1 if roll>0 else .72)-droop,
            pitch_dem-mix,pitch_dem+mix,yaw_dem,yaw_dem,
            .64*self.flap+.098*roll,.64*self.flap-.098*roll,slat,slat)
   rates=(3.9,3.9,3.15,3.15,3.6,3.6,.82,.82,1.16,1.16)
   for j in range(10):
    error=clamp(targets[j],-1.,1.)-self.surfaces[j]
    # Limit acceleration as well as speed, including abrupt keyboard reversals.
    limit=rates[j]*(1.-.22*fast)
    omega=33. if j<6 else 15.
    v=self.surface_speed[j]
    accel=omega*omega*error-2.*omega*v
    v=clamp(v+dt*clamp(accel,-limit*22,limit*22),-limit,limit)
    if abs(error)<.00007 and abs(v)<.003:v=0.
    self.surfaces[j]=clamp(self.surfaces[j]+v*dt,-1,1)
    self.surface_speed[j]=v
   mx=43000*(fly*(6.7*self.ail-.44*p)+(1-fly)*clamp((demand-p)*6,-5.8,5.8))
   my=211000*((qref-q)*7.2*(1-fly)+fly*2.88*(self.tail-.31*alpha))
   mz=239000*((rref-r)*8.4*(1-fly)+fly*2.1*self.rud)
   for key,val,mom in zip('xyz',(fx,fy,fz),(mx,my,mz)):
    f['external_reactions/force'+key+'/magnitude']=val/4.44822
    f['external_reactions/moment'+key+'/magnitude-lbsft']=mom/1.35582
   f.run()
   if alt>1.1:self.ever=True
   if (z<-137 and abs(x)>12.5) or z<-193:self.fail=1
   elif alt<1 and (abs(x)>(14 if z<0 else 29) or z>4000):self.fail=2
   elif alt<.16 and self.ever and (self.gear>.1 or up< -5):self.fail=3
   elif not math.isfinite(x+z+h):self.fail=4
  return [z,x,h,a*180/pi,y*180/pi,b*180/pi,ias*1.94384,hypot(vn,ve),alt,self.power,self.gear,self.time,self.spin,up,wind,self.fail,5 if alt>120 else 4 if self.ever else 3 if not self.taxi else 2 if self.stop else 1,self.ail,self.tail,self.rud,self.flap,alpha*180/pi,self.load,self.brake,self.arc,f["atmosphere/T-R"]/1.8-273.15,*self.surfaces,vt/sqrt(1.4*287.05*f["atmosphere/T-R"]/1.8),vn,ve,up,-wind*cos(dr),-wind*sin(dr),vert,vt]
if __name__=='__main__':
 if '--test' in sys.argv:
  for w in range(4):
   s=Flight()
   for i in range(82):out=s.run(120,0,0,0,0,0,w)
   print(w, [round(v,2) for v in out])
   assert out[8]>120 and not out[15]
 else:
  s=Flight()
  if '--valley' in sys.argv:s.run(120*66,0,0,0,0,0,0)
  if '--clouds' in sys.argv:s.run(120*55,0,0,0,0,0,0)
  if '--sunset' in sys.argv:s.run(120*97,0,0,0,0,0,0)
  if '--sonic' in sys.argv:
   s.run(120*97,0,0,0,0,0,0)
   s.auto=False
   s.run(120*5,1,0,0,0,0,0)
  if '--long' in sys.argv:s.run(120*1124,0,0,0,0,0,0)
  if '--high' in sys.argv:s.cruise()
  if '--range' in sys.argv:s.run(120*152,1,0,0,0,0,0)
  for line in sys.stdin:
   if line.strip()=='quit':break
   if not line.strip():continue
   items=line.split()
   seq,n,auto=map(int,items[:3])
   gas,turn,pull,yaw=map(float,items[3:7])
   brake,w,gear,reset=map(int,items[7:])
   if reset:s=Flight()
   s.valley=bool(gear&4)
   s.storm=bool(gear&8)
   s.auto=bool(auto)
   if gear&1 and s.ever:s.retract=not s.retract
   if gear&2:
    s.arc=0 if s.arc else 1
    s.elapsed=0.
   out=s.run(min(60,n),gas,turn,pull,yaw,brake,w)
   print('KS',seq,*('%.7f'%i for i in (out if '--airmotion' in sys.argv else out[:37] if '--mach' in sys.argv else out[:36])),flush=True)
