# 전장 작업본과 민우 통합

콜로세움 전용판과 전장판은 서로 다른 진행 규칙을 쓴다. 전장판은 5라운드, 4라운드부터 승마, 날씨에 따른 이동과 관객 반응, 부상에 따른 자세와 카메라를 사용한다. 콜로세움판은 6연전과 별도 장비 및 전투 규칙을 유지한다.

[전장판 조작법](전장%20안내.txt)에서 승마와 날씨 설정을 확인할 수 있다.

두 작업본의 파일을 같은 폴더에 덮어쓰면 입력과 부상 처리 코드가 충돌한다. 전장판을 재현할 때는 별도의 복사본을 만들고 이쪽 민우 관련 코드만 패치로 전달한다. 전장판의 게임 코드, 컴파일된 플러그인과 에셋은 로컬에 유지한다.

## 전장 통합 검사

UE 5.9에서 같은 시점의 전장 C++ 소스와 Windows Development 패키지를 준비한다. 소스나 플러그인이 바뀌어 패키지 데이터와 호환되지 않으면 전장 쪽에서 다시 쿠킹한다. 아래 예시는 저장소 루트의 PowerShell 7에서 실행한다.

```powershell
./Scripts/prepare_field.ps1 -Field 'D:\Field\BBAEBIUS' -Windows 'D:\Field\Stage\Windows' -Name FieldTest
./Scripts/verify_field.ps1 -Copy 'MinwooBuild\FieldTest'
$run = Get-ChildItem MinwooBuild\FieldTest -Directory -Filter 'Run-*' | Sort-Object Name -Descending | Select-Object -First 1
./Scripts/field_tour.ps1 -Run $run.FullName
./Scripts/record_field.ps1 -Run $run.FullName -Stage 4
```

- `prepare_field.ps1`은 원본을 읽기만 한다. `MinwooBuild` 안에 새 복사본을 만들고 `Saved/Field-Pilot.patch`를 적용한다. 복사본이 이미 있으면 새 이름을 사용한다.
- 패치에는 원래 캐릭터의 가이드 2,048개를 읽는 머리카락 처리, 어깨를 따르는 망토, 안장 충돌 보정, 발목에 부착하는 샌들이 있다. 전장 쪽의 기존 `UInletLockData`를 사용한다. 관중에게는 망토 계산을 적용하지 않는다.
- `verify_field.ps1`은 복사본을 컴파일하고 원본 저장 파일과 분리해 세 번 실행한다. 5연승, 기마 로딩, 머리카락의 렌더러 전송, 무한전과 패배 후 재시작, 엔진 입력과 부상 초기화를 확인한다.
- `field_tour.ps1`은 날씨와 기마, 관중, 부상 동작을 13개 시점에서 캡처한다. 정해진 입력과 부상을 주입하는 테스트다. `record_field.ps1`은 실제 게임 화면과 24kHz PCM을 사용하며 지정한 라운드에 맞춰 이전 보상을 검 강화에 배정한다. 영상은 자동 입력으로 진행한다.
- 전장 이동 코드의 횡단 시간을 재려면 `g++ -std=c++17 -O2 -I 'D:\Field\BBAEBIUS\Source\BBAEBIUS' Tests/field_traverse.cpp -o Saved/field.exe` 후 `./Saved/field.exe`를 실행한다. 상대와 부딪히지 않는 직선에서 정지 상태로 출발한다. 맑은 날 240m를 약 15초에 달리는지 검사하며 폭우와 겨울에는 감속 시간을 따로 기록한다.

## 패치와 테스트 범위

`python -X utf8 Scripts/strand_patch.py <전장 소스 경로> --dress`는 상대 작업본의 자동 전투 조작을 유지한 채 민우의 의상과 머리카락을 적용할 패치를 만든다. `--pilot`까지 붙이면 검증용 최종전 입력을 방어와 찌르기 조합으로 바꾼 별도 패치를 만든다. 두 패치는 같은 코드를 포함하므로 중복 적용하지 않는다. 게임을 직접 플레이할 때의 입력이나 난이도는 바꾸지 않는다.

`Tests/field_campaign.cpp`는 전장 소스의 `Duel.h`와 `Scripts/FieldPilot.h`에 연결해 30~240Hz의 13개 조건에서 일반 방어, 받아치기, 우승, 무한전과 재시작을 검사한다. 전장 프로젝트를 준비한 뒤 실행한다.

```powershell
g++ -std=c++17 -O2 -Wall -Wextra -Werror -I Scripts -I MinwooBuild/FieldTest/BBAEBIUS/Source/BBAEBIUS Tests/field_campaign.cpp -o Saved/campaign.exe
./Saved/campaign.exe
```

영상과 4가지 검사를 마친 후 `python -X utf8 Scripts/package_field.py $run.FullName`을 실행하면 `MinwooBuild/Field`에 검증한 Windows 폴더와 압축 파일을 복사한다. Python 3.11 이상에서 사용할 수 있다. 사용자 전용 캐릭터 자료가 포함되어 있으므로 바이너리와 패치 파일은 공유 저장소에 올리지 않는다.

## 실측 동작을 적용한 개발판

민우의 기본 모션과 별개로 [추가 동작 21개](MOTION.md)를 몸통과 팔다리에 혼합한다. 손이 땅에 닿을 때만 주변 프레임의 팔꿈치 방향을 투영해 급격한 반전을 줄인다. 140_03의 원본 547~549프레임에서 한 프레임에 85.30도 변하던 구간이 있었다. 보정한 SideR 클립 전체에서 가장 큰 관절 회전은 15.73도다. 수치는 60Hz로 내보낸 회전값의 인접 프레임 사이 각도다. 화면에서 최종 혼합된 포즈와는 다를 수 있다.

전장 작업본의 Retarget.py, CMUTakes.json과 해시가 일치하는 로컬 BVH 캐시가 필요하다. Python에 NumPy와 SciPy가 있어야 한다. 아래 예시는 빈 MotionTest 폴더를 생성한다. 이미 존재하는 경우 새 이름을 정해 모든 명령에 동일하게 사용한다.

```powershell
$field = 'D:\Field\BBAEBIUS'
$cache = 'D:\Field\data\cmu'
python -B Tests/field_motion.py $field $cache
python -B Scripts/pole_patch.py $field
python -B Saved/FieldMotion/Scripts/Retarget.py $cache
python -B Tests/field_clips.py Saved/FieldMotion/Content/Field/Movement.bin
./Scripts/prepare_field.ps1 -Field $field -Windows 'D:\Field\Stage\Windows' -Name MotionTest
./Scripts/stage_motion.ps1 -Name MotionTest
./Scripts/verify_field.ps1 -Copy MinwooBuild/MotionTest -Stage MotionStage
$run = Get-ChildItem MinwooBuild/MotionTest -Directory -Filter 'Run-*' | Sort-Object Name -Descending | Select-Object -First 1
./Scripts/field_tour.ps1 -Run $run.FullName
./Scripts/field_kinetics.ps1 -Run $run.FullName
python -B -X utf8 Scripts/package_field.py $run.FullName --motion
./Scripts/record_field.ps1 -Run $run.FullName -Stage 5
```

UE 5.9에서 별도 pak 파일은 대응하는 IoStore 인덱스가 없으면 로드되지 않을 수 있다. stage_motion.ps1은 격리한 사본에서만 기존 UFS 파일을 다시 묶고, 모두 다시 풀어 파일별 내용이 같은지 검사한다. 에셋 본체와 IoStore 인덱스는 같은 빌드의 것을 유지한다.

field_kinetics.ps1은 9개 상황의 시작 상태를 강제로 설정한다. 상황별 165프레임에서 골반, 발목, 손목, 팔꿈치, 머리와 검의 높이를 읽고 장면당 10장의 화면을 남긴다. 뼈 중심의 높이이며 접촉면 전체의 최저 높이는 아니다. 이 검사는 실제 전투에서 부상이 발생하는 빈도를 재는 용도로 쓰지 않는다.

## 검과 몸의 궤적을 사용하는 전장판

전장 소스에 EdgeRig.inl, Contact.h 및 Kinetics.inl이 모두 있는 버전에서 위의 prepare_field.ps1에 `-Contact`를 추가한다. 초당 12m로 스쳐 가는 칼끝과 피격 캡슐이 0.5mm 또는 2mm 겹치는 경우와 0.5mm 떨어진 경우를 24·30·60·120·240Hz에서 확인한다. 프레임 안에서 칼끝이 가장 가까워지는 시점을 100가지로 바꾸고, 원점과 105m 지점에서 반복한다.

추가 확인 명령은 다음과 같다. verify_field와 field_tour, field_kinetics를 마친 실행 폴더를 사용한다. 조작 안내는 [무기와 방패의 접촉](CONTACT.md)에 있다.

```powershell
./Scripts/rider_study.ps1 -Copy MinwooBuild/MotionTest
python -B Tests/field_touches.py "$($run.FullName)/ArenaVerify.log"
python -B -X utf8 Scripts/package_field.py $run.FullName --edge
```

기마 시점 검사는 상대가 공격하지 않게 둔 채 접근, 주시, 검 휘두르기와 자유 시점 복귀를 확인한다. 본 경기의 상대 행동은 그대로 유지한다. 자동 입력은 기본값에서 최종전에 접근하면서 힘을 모아 내려벤다. verify_field.ps1에 `-PilotStyle 3`을 주면 최종전에 다리를 노려 찌른다. 4는 다리 모아베기이고, 9는 내려서 찌르는 방식이다. field_strategies.ps1은 최종전만 따로 시작해 공격을 비교하는 진단용이다. 해당 결과는 배포용 완주 검증에 쓸 수 없다. 조준 부위와 실제 접촉 부위가 달라도 유효한 접촉이다. 자세와 목표를 바꿨을 때 결과가 달라지는지 기록한다. 검의 궤적을 사용하지 않는 이전 전장판과는 같은 입력의 결과가 다를 수 있다.
