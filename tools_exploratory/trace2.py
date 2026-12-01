import cv2, numpy as np
im=cv2.imread('p14-14.png',0); h,w=im.shape
bw=(im<140).astype(np.uint8)
L=45
H=cv2.morphologyEx(bw,cv2.MORPH_OPEN,cv2.getStructuringElement(cv2.MORPH_RECT,(L,1)))
V=cv2.morphologyEx(bw,cv2.MORPH_OPEN,cv2.getStructuringElement(cv2.MORPH_RECT,(1,L)))
# thicken slightly so lines are contiguous
def segs(M):
    n,lab,st,cen=cv2.connectedComponentsWithStats(M,connectivity=8)
    return n,lab,st
nh,lh,sh=segs(H); nv,lv,sv=segs(V)
print('H',nh-1,'V',nv-1)
dots=np.load('dots.npy')
t=8
edges=[]
dot_xy=dots
def near_dot(x,y):
    d=np.hypot(dot_xy[:,0]-x,dot_xy[:,1]-y)
    return (d<14).any()
for i in range(1,nh):
    x0,y0,wd,ht,_=sh[i]; x1=x0+wd; yc=y0+ht/2
    for j in range(1,nv):
        X0,Y0,W2,H2,_=sv[j]; Y1=Y0+H2; xc=X0+W2/2
        if x0-t<=xc<=x1+t and Y0-t<=yc<=Y1+t:
            cross = (x0+t<xc<x1-t) and (Y0+t<yc<Y1-t)
            if (not cross) or near_dot(xc,yc):
                edges.append((i,nh+j))
# union find
par=list(range(nh+nv))
def f(a):
    while par[a]!=a:
        par[a]=par[par[a]]; a=par[a]
    return a
for a,b in edges: par[f(a)]=f(b)
np.save('seg_par.npy',np.array([f(i) for i in range(nh+nv)]))
import pickle
pickle.dump((nh,nv,sh,sv),open('segs.pkl','wb'))
print('edges',len(edges))
