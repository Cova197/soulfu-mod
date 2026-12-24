import sys
from ddd import DDD
from PIL import Image,ImageDraw
ARMS=[(4,6),(6,8),(5,7),(7,9)]; LEGS=[(14,12),(12,10),(15,13),(13,11),(51,14),(52,15)]; BODY=[(27,28),(17,16),(28,4),(28,5),(26,10),(26,11),(28,17)]; 
def draw(frames,path,cols=13,S=150,views=('side','front'),weap=True):
    rows=(len(frames)+cols-1)//cols; im=Image.new('RGB',(cols*S,rows*S*len(views)),'white'); d=ImageDraw.Draw(im)
    for k,f in enumerate(frames):
        for vi,v in enumerate(views):
            ox=(k%cols)*S+S//2; oy=((k//cols)*len(views)+vi+1)*S-14
            def P(j):
                x,y,z=f['j'][j]; h={'side':y,'front':-x,'top':x}[v]; 
                if v=='top': return (ox+x/85, oy-S/2-y/85)
                return (ox+h/85,oy-z/85)
            d.line([(ox-S//2,oy),(ox+S//2,oy)],fill='#ccc')
            for L,c in((BODY,'black'),([ARMS[0],ARMS[1]]+[LEGS[0],LEGS[1],LEGS[4]],'red'),([ARMS[2],ARMS[3]]+[LEGS[2],LEGS[3],LEGS[5]],'blue')):
                for a,b in L: d.line([P(a),P(b)],fill=c,width=3)
            for a,b,c in((54,56,'orange'),(53,55,'green'),(58,57,'purple')):
                pa,pb=P(a),P(b); 
                e=(pa[0]+(pb[0]-pa[0])*3,pa[1]+(pb[1]-pa[1])*3); d.line([pa,e],fill=c,width=2)
            d.text((ox-S//2+3,oy-S+16),f"{k} e{f['fl']}",fill='black')
    im.save(path)
if __name__=='__main__':
    m=DDD('/home/claude/mod/datadir/PLAYER.DDD')
    for i in(4,5,6,7,8,9,10,11,12,13,14,15,16,17,26,27,28,51,52,53,54,55,56,57,58): print(i,m.frames[1]['j'][i],end=' ')
    print()
    for n,a in(('walk',2),('slash',15),('thrust',13),('bash',11)): draw([f for f in m.frames if f['a']==a][::2],n+'.png')
