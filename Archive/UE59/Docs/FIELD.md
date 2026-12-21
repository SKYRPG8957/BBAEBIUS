# 전장과 다른 PC에서의 개발

## 실행

Windows 안의 BBAEBIUS.exe를 연다. 다른 PC로 보낼 때에는 Windows 폴더 전체가 필요하다. DX12와 SM6를 지원하는 환경이 기준이다. 이 버전은 개인 에셋을 포함한 로컬 개발용이다.

- 지름 240m의 원형 경기장에서 1대1 결투를 진행한다. 주변의 다른 결투는 승패를 결정하지 않는다. F로 상대를 주시한다. 왼쪽 Ctrl은 걷기다.
- 4전부터 군마를 타고 등장한다. H로 내리고 다시 탈 수 있다. 멀어지면 H로 부른다. 말 위에서는 일반 회피를 할 수 없다. 가속·회전과 근접 시 감속이 적용된다. 맑은 날, 주시 해제, 정지 상태에서 정면으로 달릴 때 양 끝을 약 15초에 횡단한다.
- F3은 이동 속도와 렌더링 정보다. F5로 TSR, DLAA, DLSS 품질과 균형을 전환한다. 지원되는 환경에선 DLSS 품질로 시작한다. 미지원 환경과 NVIDIA 플러그인이 없는 소스 빌드는 TSR을 사용한다.
- F6은 맑음, 소나기, 겨울, 자동 순서로 바꾼다. 비와 눈이 그친 뒤 땅은 서서히 마르거나 녹는다. 비에 젖은 군마는 색·광택·잔털이 바뀐다. 번개는 양측에 영향을 줄 수 있다.
- 카메라와 무기, 낙상, 호흡과 출혈, 보상 처리는 [피해 규칙](IMPACT.md)을 따른다. F1에서 키를 다시 볼 수 있다.

## 다른 Windows PC

1. UE 5.9와 C++ 빌드 도구가 있는 PC에 비공개 BBAEBIUS 폴더를 통째로 옮긴다. 에디터가 닫힌 상태에서 실행한다. 다른 엔진 빌드에서 생성한 Binaries나 Intermediate는 재사용하지 않는다. 공개 패치만으로는 민우와 개인 제작 자료가 복원되지 않는다.
2. 개발용 자료는 Content/Headland, Content/BBAEBIUS/Generated, Content/Field, ArtSource에 있다. 로컬 사본에는 이 PC에서 사용한 Plugins/RTX도 들어 있다. 다른 PC에서 플러그인을 사용하지 않을 때는 Plugins/RTX를 프로젝트 밖으로 옮기고 다시 빌드한다. 파이썬 스크립트가 원본 모델을 수정하지 않도록 별도 프로젝트에 스테이징한다. [원본 대응표](CAST.md)를 참고한다. Git에는 코드, 생성기와 집계표만 넣는다.
3. PowerShell에서 프로젝트 루트로 이동해 아래 명령을 사용한다. Engine 폴더가 기본 경로이면 EngineRoot를 생략할 수 있다. 소스 빌드에서 DLSS를 원하면 5.9용 DLSS와 StreamlineNGXCommon 두 폴더가 든 로컬 경로를 RtxRoot로 준다. 플러그인 사용 권한과 버전은 해당 PC에서도 확인한다. 플러그인을 제공하지 않으면 에디터 모듈을 다시 빌드해 TSR로 개발할 수 있다.

```powershell
./Scripts/Package.ps1 -EngineRoot "D:\UE_5.9\Engine"
./Scripts/VerifyArena.ps1 -Windows "./Packaged/Windows"
```

원본에서 새로 만드는 경우에는 Python 3.11 환경에 numpy, scipy, pillow, mediapipe를 설치한다. ArtSource에 Warhorse.glb와 1536×1024 Faces.png를 두고, FaceTask로 MediaPipe face_landmarker.task 파일 경로를 준다. 로컬 완성본의 Heads.bin과 Coat.bin을 그대로 쓰면 얼굴 추출 단계를 생략한다. Python 명령의 경로는 -Python으로 지정한다. 기존 플러그인이 있으면 스크립트가 덮어쓰지 않는다.

```powershell
./Scripts/Package.ps1 -Headland "D:\Assets\Headland" -FaceTask "D:\Models\face_landmarker.task" -RtxRoot "D:\Assets\Headland\Plugins\RTX"
```

엔진이 없는 PC에서는 C++17로 `bash Scripts/test.sh`를 실행한다. 원자료를 옮기지 않아도 된다. 테스트 전용 옵션은 Development 빌드에서만 작동한다. -ArenaTour는 근거리 관중, 기마, 비, 눈, 얼굴 정면과 측면, 부상과 포복을 고정 시점에서 촬영한다.

## 제작 자료와 한계

**War Horse** by [vinish.dev](https://vinish.dev/free-3d-models/horses), licensed under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Adapted for Unreal Engine with wet materials, skinned fur, a mane and mounted animation. 이 안내와 IMPACT.md의 데이터 크레딧을 실행판과 함께 유지한다. NVIDIA 플러그인 소스와 개인 자료는 공개 패치에서 제외한다.

검투사는 [Royal Armouries](https://royalarmouries.org/objects-and-stories/stories/the-world-of-the-gladiators)와 [만하임 대학교 비문 자료](https://gladiators.geschichte.uni-mannheim.de/index.php?id=252&page=detailsgladiator)를 참고했다. 신인 마르쿠스 아틸리우스, 3승 기록의 켈라두스, 13전의 우르비쿠스, 14승의 힐라루스, 34전 21승의 플람마 순서다. 등장 순서·숙련도·무기·동작은 게임에서 정했다. 전적이 알려지지 않은 항목은 0승이나 무패로 단정하지 않는다.

얼굴은 시대적 인상을 상상해 그린 6장으로 제작했다. 478개 랜드마크로 정면의 깊이·UV를 만들고 머리 뒤를 연장했다. 실존 인물의 외모를 확인할 수 있는 스캔은 없다. 표정·관절 구현은 민우 쪽이 더 상세하다. 관중은 가장 가까운 28석에 골격 애니메이션을 재사용한다. 22개 구역의 7,317명은 간략화한 3D 형상과 얼굴 텍스처, GPU에서 시간차를 두고 적용하는 몸·팔·손 움직임을 쓴다. 가까이서 볼 때 인물과 옷의 반복, 재질과 실루엣의 한계가 남는다. 주변 전투와 관중은 독립적인 전투 AI나 전원 개별 모션 캡처를 쓰지 않는다. 꽃은 가까울 때 관중석에서 날아오고 중앙에서는 인접한 공중에서 연출한다.
