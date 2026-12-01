import cv2, numpy as np, pickle
circ=np.load('circ.npy'); par=np.load('seg_par.npy')
nh,nv,sh,sv=pickle.load(open('segs.pkl','rb'))
im=cv2.imread('p14-14.png',0)
bw=(im<140).astype(np.uint8)
H=cv2.morphologyEx(bw,cv2.MORPH_OPEN,cv2.getStructuringElement(cv2.MORPH_RECT,(45,1)))
V=cv2.morphologyEx(bw,cv2.MORPH_OPEN,cv2.getStructuringElement(cv2.MORPH_RECT,(1,45)))
_,lh=cv2.connectedComponents(H,connectivity=8); _,lv=cv2.connectedComponents(V,connectivity=8)
def net_at(x,y,r):
    ids=set()
    for ang in np.linspace(0,2*np.pi,48,endpoint=False):
        for rr in (r+3,r+6,r+9):
            xx=int(round(x+rr*np.cos(ang))); yy=int(round(y+rr*np.sin(ang)))
            if 0<=yy<lh.shape[0] and 0<=xx<lh.shape[1]:
                if lh[yy,xx]>0: ids.add(par[lh[yy,xx]])
                if lv[yy,xx]>0: ids.add(par[nh-1+lv[yy,xx]] if False else par[nh+lv[yy,xx]])
    return ids
sel=[c for c in circ if 900<c[0]<1150 and 1750<c[1]<3300]
sel=sorted(sel,key=lambda c:(c[1],c[0]))
for c in sel: print(int(c[0]),int(c[1]),int(c[2]),sorted(net_at(*c)))
print('---')
circ2=cv2.HoughCircles(cv2.GaussianBlur(im,(5,5),0),cv2.HOUGH_GRADIENT,dp=1,minDist=10,param1=100,param2=11,minRadius=7,maxRadius=15)[0]
sel=[c for c in circ2 if 1150<c[0]<1600 and 1950<c[1]<3300]
sel=sorted(sel,key=lambda c:(c[1],c[0]))
for c in sel: print(int(c[0]),int(c[1]),int(c[2]),sorted(int(i) for i in net_at(*c)))
