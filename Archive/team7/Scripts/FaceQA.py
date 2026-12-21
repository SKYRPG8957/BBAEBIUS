"""Measure the visible region of Urbicus in ArenaTour. No identity matching."""
from pathlib import Path
import sys
import numpy as np
import mediapipe as mp
from PIL import Image
from scipy.spatial import ConvexHull
from skimage.draw import polygon2mask
from skimage.transform import SimilarityTransform, warp
from skimage.metrics import structural_similarity

task = mp.tasks.vision.FaceLandmarkerOptions(
    base_options=mp.tasks.BaseOptions(model_asset_path=sys.argv[1]),
    num_faces=1, min_face_detection_confidence=.34)
detector = mp.tasks.vision.FaceLandmarker.create_from_options(task)
def measure(frame):
    frame = np.ascontiguousarray(frame)
    result=detector.detect(mp.Image(image_format=mp.ImageFormat.SRGB,data=frame))
    if not result.face_landmarks:
        raise ValueError('No landmarks. Check the frontal shot and lighting.')
    return np.array([(p.x*frame.shape[1],p.y*frame.shape[0]) for p in result.face_landmarks[0]])

def luminance(a):
    return np.dot(a.astype(float)/255,[.2126,.7152,.0722])

root=Path(__file__).resolve().parents[1]
reference=np.array(Image.open(root/'ArtSource/Faces.png').convert('RGB'))[:512,1024:1536]
a=measure(reference)
visible=list(ConvexHull(a[:468]).vertices)
mask=polygon2mask((512,512),a[visible][:,::-1])
for n in (337,375):
    view=np.array(Image.open(Path(sys.argv[2])/f'Tour{n}.png').convert('RGB'))
    b=measure(view)
    anchors=[33,263,1,61,291]
    fit=SimilarityTransform.from_estimate(b[anchors],a[anchors])
    if not np.isfinite(fit.params).all():
        raise ValueError('Landmark registration failed')
    err=np.linalg.norm(fit(b)-a,axis=1).mean()/np.linalg.norm(a[234]-a[454])
    projected=warp(luminance(view),fit.inverse,output_shape=(512,512))
    _,similarity=structural_similarity(luminance(reference),projected,data_range=1,full=True)
    print(f'Tour{n} mean normalized error {err:.4f}, masked luminance SSIM {similarity[mask].mean():.4f}')
