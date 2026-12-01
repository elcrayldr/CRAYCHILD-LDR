import cv2, numpy as np
from scipy import ndimage as ndi
im=cv2.imread('p14-14.png',0); h,w=im.shape
bw=(im<140).astype(np.uint8)
print(w,h, bw.mean())
# line width estimate: horizontal run lengths at a sample
# dots via opening with disk
k=cv2.getStructuringElement(cv2.MORPH_ELLIPSE,(13,13))
dots=cv2.morphologyEx(bw,cv2.MORPH_OPEN,k)
n,lab,st,cen=cv2.connectedComponentsWithStats(dots)
print('dots',n-1)
# circles
circ=cv2.HoughCircles(cv2.GaussianBlur(im,(5,5),0),cv2.HOUGH_GRADIENT,dp=1,minDist=12,param1=100,param2=14,minRadius=8,maxRadius=14)
print(None if circ is None else circ.shape)
np.save('dots.npy',cen[1:])
if circ is not None: np.save('circ.npy',circ[0])
