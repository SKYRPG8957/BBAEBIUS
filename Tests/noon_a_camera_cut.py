from pathlib import Path
src=Path(__file__).resolve().parents[1]/'Source/BBAEBIUS'
s=(src/'ArenaMode.cpp').read_text('utf-8-sig')
assert s.count('PlaceArenaCamera(PlayerOwner,ViewCamera,')==2
assert 'ViewCamera->SetActorLocationAndRotation' not in s
assert 'SetGameCameraCutThisFrame()' in s
assert 'Runtime->SurfaceCheck&&Runtime->SurfaceRun.capture()==3' in s
method=s.split('void PlaceArenaCamera(',1)[1].split('int ReadButtons',1)[0]
assert 'Shift>280.*280.' in method and 'Heading<.32' in method
assert 'Occlusion' not in method and 'FlushRenderingCommands' not in method
print('court and arena share the camera cut, no blanket culling override')
