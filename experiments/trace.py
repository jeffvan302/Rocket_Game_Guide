"""Create numerical oracles from the separately installed reference application."""
from pathlib import Path
import sys
sys.path.insert(0,sys.argv[1])
from rocket_lander.config import AppConfig
from rocket_lander.environment import RocketLanderEnv

lines=[]
for kind,(x,y,vx,vy,a) in enumerate([(0,4.05,0,-1,0),(22,10,2,-3,.25),(64,90,12,0,.3),(0,90,0,0,.01)],1):
    c=AppConfig()
    if kind==4:
        c.physics.max_steps=8
    env=RocketLanderEnv(c.physics,c.rewards)
    env.reset(11)
    s=env.state
    s.x,s.y,s.vx,s.vy,s.angle=x,y,vx,vy,a
    s.last_distance=env._distance_to_pad(x,y)
    i=0
    while True:
        action=[-.1,.05] if kind==4 else [-.9,.0]
        obs,r,done,info=env.step(action)
        lines.append(' '.join(map(str,[kind,x,y,vx,vy,a,*action,s.x,s.y,r, *obs])))
        if done:
            assert info[['','landed','crashed','offscreen','timeout'][kind]]
            break
Path('tests/traces.txt').write_text('\n'.join(lines)+'\n')
