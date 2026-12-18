# A 장비 파손 장면 검수

UE 전역 Forward 유틸리티와 같은 이름의 전진 입력을 명시적으로 구분한다. 독립 검사에도 전역 함수가 보이는 환경을 만들어 양쪽 카메라에서 전진과 후퇴를 검증한다.

적용 대상은 CP03의 Development 빌드다. GearStress와 C09a 접촉 어댑터, ShieldBreakView, WeaponRemnant 및 WeaponBreakView의 휨 패치가 먼저 필요하다. Shipping에는 포함하지 않는다.

## 적용 지점

`ArenaMode.cpp`의 기존 자동 검수와 같은 구간에 다음 연결을 추가한다.

1. FArenaRuntime의 ShieldCheck.inl 옆에 `#include "FractureCheck.inl"`. Verify 식에 FractureCheck를 포함하고 Shipping 상수는 false로 둔다.
2. Verify 입력 선택의 첫 분기를 `FractureCheck?FractureKeys():`로 둔다. DirectionTest 직전 `if(FractureCheck)FractureMouse(MouseX,MouseY);`를 호출하고 LiveBlade의 첫 식을 `(!Verify||FractureCheck)`로 바꾼다. 일반 카메라와 마우스 감도 경로는 공유한다.
3. 실제 Blade.sample이 수락한 Hero → Rival 접촉에서 `GearStress::strike`를 한 번 실행한 다음, 개발 빌드에서 `if(Runtime->FractureCheck)Runtime->Fracture.Watch(Input,Result);`를 호출한다. 실패한 결과나 반대 방향을 대신 넣지 않는다. 휨 갱신을 위해 파손 전에도 수락한 모든 접촉을 Hero.WeaponView.Contact로 전달한다.
4. 개발용 카메라에서 ShieldView 옆에 `if(Runtime->FractureCheck){ViewCamera->GateOffset=FVector2D::ZeroVector;Runtime->FractureView(Rival,Eye,Aim,Lens,Post);}`. Audio의 진단 분기에서 RideFilm 앞에 `if(FractureCheck){FractureMix();return;}`.
5. Champion이나 상점으로 전환되기 전에 장비 리셋을 공통 처리한다. 이 검수도 각 라운드 시작 전 purse.mace만 설정한 뒤 Game::round를 호출한다. 키트와 ID는 게임에서 부여한다. 처음 44틱에 장비 종류, 방패와 무기 유무, 잔류 손상 및 이중 소환을 검사한다.

## 실행과 판정

```powershell
& $DevelopmentExe -ArenaFractureCheck -unattended -nosound -usefixedtimestep -fps=60 -windowed -ResX=1600 -ResY=900 -log
```

기본 실행은 주요 장면 PNG와 매 틱 metrics.csv를 Saved/FractureCheck의 새 GUID 폴더에 남긴다. 포즈 계산은 60Hz다. Chaos도 같은 간격으로 돌도록 고정 물리 시간으로 실행한다. 별도 자동화 플래그를 함께 쓰지 않는다. `-ArenaFracturePlan=0`부터 `5`까지는 시작 거리와 방향을 바꾼다. 기본값은 2로, 오른쪽 베기를 철퇴 1.72m, 검 1.82m에서 시도한다. 4는 반대쪽에서 1.88m와 1.98m로 시작한다. `-ArenaFracturePOV`는 3인칭 플레이 카메라를 유지한다. `-ArenaFractureFirstPerson`은 1인칭 카메라를 유지하며 휠 버튼 없이 마우스로 방향을 지정한다. 3인칭에서만 휠 버튼을 잡는다. 두 모드를 별도 실행해 결과를 비교한다. `-ArenaFractureFilm`을 추가하면 30fps PNG와 같은 구간의 48kHz 2채널 signed 16-bit little-endian 오디오가 생성된다. 대기 구간 일부는 생략된다. 원래 시간은 CSV의 tick에서 확인한다. 기본 캡처와 영상 모두 2GiB 미만의 여유 공간에서 중단하며 이전 결과를 덮어쓰지 않는다.

```powershell
ffmpeg -framerate 30 -start_number 0 -i "%05d.png" -f s16le -ar 48000 -ac 2 -i stereo-48000.s16le -c:v libx264 -crf 16 -pix_fmt yuv420p -c:a aac -movflags +faststart fracture.mp4
```

영상은 저장된 폴더에서만 인코딩한다. 영접촉 또는 실패 영상도 품질 판단에 쓰므로 로그의 두 CASE와 END 결과를 영상과 같이 읽는다. 파일 누락, 음소거로 인한 무음, 검수 실패 시 종료 코드는 1이다. 접촉 기록의 energy_index는 게임용 조정값이며 측정된 힘의 단위가 아니다. 법선 접근 속도와 입사각, 부딪힌 위치, 손잡이에서의 거리, 림과 측하중 비율을 함께 기록한다. frame이 -1인 줄은 저장하지 않은 틱이다.

- 첫 장면은 철퇴로 목재 원형 방패를 반복 공격한다. 마지막 충돌은 막혀야 한다. 2~3편의 실제 조각이 바닥에 떨어져야 하며 상대는 가드를 재시도하지만 다시 막을 수 없어야 한다. 새 공격에서 실측된 신체 접촉과 체력 감소를 요구한다.
- 두 번째 장면은 검 옆면이 테두리에 부딪히는 공격을 반복한다. 파손 전 보이는 실제 휨, 파손 후 손에 남는 45~51cm 원본 파편, 떨어지는 날끝 하나를 요구한다. 검 파손 후 상대가 방패를 내리는 것은 대련 지시다. 기존 간격에서 먼저 찌른 뒤 실측 피격 없이 공격을 회수하고, 일반 이동으로 1.2m 안까지 접근해 다른 공격 일련번호로 찔러야 한다. 장면 자체는 긴 거리에서 접촉이 없었다는 것만 검증한다. 같은 궤적을 전체 길이로 다시 검사하는 대조 실험은 독립 테스트에 한정한다.
- 각 조각의 표시 여부, 물리 활성화, 원본 중복, 실제 정점 최저점과 바닥 간격을 읽는다. 최소 12틱 안정, 16틱 이내 원본 교체, 1회 이상 실제 낙하, 별도 공격 일련번호와 공격 회복까지 확인한다. 프레임별 event_mask의 비트는 1 방어, 2 하중, 4 파손, 8 조각 표시, 16 착지, 32 후속 유효타, 64 휨, 128 파손 후 재방어 결함, 256 회복, 512 방패 없이 방어 시도, 1024 기존 간격에서 찌르기 시작, 2048 피격 없이 회수함이다.
- 검수는 초기 배치와 대련 상대의 이동 고정, 가드 지시와 입력만 제어한다. 고정 대련이므로 자유 AI 품질은 따로 본다. 임계치나 체력, 파손 상태, 메시 위치를 강제 변경하지 않는다. 실제 모션이 필요한 접촉을 만들지 못하면 그대로 실패한다. 숫자가 통과해도 화면에서 자루의 미끄러짐, 손과의 간격, 약한 실루엣, 관통, 재질 경계, 잘못된 효과음이 보이거나 들리면 재작업한다.

## 독립 검증 범위

Tests/fracture_check.cpp는 기계식 교정 궤적과 9개 실제 방패 스트립의 C09a 스윕을 30~240Hz에서 비교한다. 방패 파손 4타, 날끝 파손 3타를 확인한다. 교정 궤적과 가상 낙하·표시 자료는 판정기 단위 테스트에만 쓰며 게임 장면에는 주입하지 않는다. 긴 검과 짧은 검의 동일 궤적에서 83cm 지점에 둔 캡슐은 온전한 무기로만 닿아야 한다. 일반 입력에서 실측 충돌을 제공하지 않는 1인칭과 3인칭 대조군은 총 24개 모두 실패해야 한다. 장비 연동 전에 canBlock이 여전히 참인 체크아웃은 목재 시나리오를 실패로 판정하는지 확인한다. 완성된 Fighter의 gear를 적용한 뒤 양쪽 후속타까지 재검증한다.

UE 컴파일, 플레이어 손 포즈로 발생하는 파손 빈도, 실제 사운드, 카메라 구도, Chaos와 영상 최종 평가는 통합 실행에서 확인해야 한다.
