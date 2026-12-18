# 검투사의 보행과 충돌 반응

이 기능은 지정 작업표와 분리한 UE 5.9 기능 브랜치에서 개발한다. 담당 작업과 다른 연출을 실험할 때는 각자 별도 복제본에서 시작한다. 로컬 생성물, 에셋, 언리얼 템플릿과 전용 자료를 Git에 추가하지 않는다. 통합 시 `ArenaMode.cpp`의 `BuildForum` 호출부와 두 검투사의 `Update` 직후, `FPerformer`의 장비 분리 순서, `FCastProxy`의 최종 보정 순서를 함께 확인한다.

## 동작

- `Forum.inl`에서 실제 배치한 돌 3,200개의 중심·가로·세로·회전·지면 위 높이를 공간 격자에 기록한다. 충돌용 복제 메시가 필요 없다. 게임 스레드에서 반경 135cm 내 가장 가까운 12개만 복사한다. 돌 표면은 둥근 타원으로 근사한다.
- `GroundPose.inl`에서 섞인 걷기·조깅·달리기 자세를 기준으로 뒤꿈치와 앞꿈치의 지지점을 찾는다. 지지 발을 월드에 고정하되 과도하게 당겨지면 풀어 준다. 골반을 먼저 이동하고 [UE의 두 관절 역운동학](https://dev.epicgames.com/documentation/unreal-engine/animation-blueprint-two-bone-ik-in-unreal-engine)으로 무릎 굽힘과 발목을 보정한다. 뼈 길이는 늘리지 않는다. 가죽 밑창은 발당 29×13 지점에서 바닥을 따라 최대 6.4mm 눌린다. 캐릭터의 원본 피부 정점은 유지한다.
- 어깨가 기둥, 외곽, 상대 방패 또는 몸통에 닿으면 접촉면으로 향하는 상대 속도를 사용한다. 가벼운 스침은 무시한다. 등·목·상완·골반·디딤발에 각각 다른 반동을 주며, 떨어지기 전에는 같은 충격을 반복하지 않는다. 보행 보정은 말 위, 쓰러짐, 발 또는 다리 상실, 회피와 전투 종료 중에 작동하지 않는다.
- `BodyReaction.h`에서 두 검투사 모두 기존 피해 상태를 읽는다. 넘어질 때는 [충격 자료](IMPACT.md)의 방향별 접촉·정착·기상 시간에 맞춰 지지 가능한 손을 뻗는다. 팔을 잃으면 방어 자세와 해당 손의 지지를 지운다. 한쪽 다리를 잃은 동안 남은 다리와 골반은 실제 이동의 도약 주기에 맞춘다. 호흡, 피로, 체온과 충격 방향은 가슴과 목, 손의 반응을 바꾼다. 자세 각도, 이동량, 저항은 모두 연출 수치다.
- 장비와 밑창은 분리된 부위를 따라간다. 출혈 방울은 절단 전에 저장한 상위 뼈의 상대 위치에서 떨어진다. 바닥 흔적은 96개로 제한하며 비가 오면 빨리 흐려진다. 렌더링에서 체력이나 공격 판정, 전투 난수를 변경하지 않는다.

## 검증

`Saved` 폴더를 만든 뒤 저장소 루트에서 실행한다.

```sh
c++ -std=c++17 -O2 -Wall -Wextra -Werror Tests/footing.cpp -o Saved/footing
c++ -std=c++17 -O2 -Wall -Wextra -Werror Tests/body_reaction.cpp -o Saved/body_reaction
Saved/footing
Saved/body_reaction
bash Scripts/test.sh
```

에디터 타깃을 빌드한 뒤 아래처럼 전용 장면을 실행한다. UE 설치본의 Third Person 템플릿이 필요하다. 프로젝트에 캐릭터가 없을 때만 로컬 설치 경로를 임시로 연결한다. 테스트가 종료되면 연결을 해제한다. 패키지에는 테스트 장면과 템플릿을 포함하지 않는다.

```powershell
& "$EngineRoot\Binaries\Win64\UnrealEditor-Cmd.exe" (Resolve-Path .\BBAEBIUS.uproject).Path -game -ArenaMotionLab -DisablePython -nullrhi -nosound -unattended -NoLiveCoding -abslog="$PWD\Saved\MotionLab.log"
Select-String -Path Saved\MotionLab.log -Pattern 'MOTION_LAB end'
```

- 30·60·120Hz에서 돌 접촉, 지지점 해제, 빠른 방향 반전, 좌우 충격과 회복, 양측의 부상·호흡·전투 중단·재시작을 검사한다. UE 장면에서는 오른발 밑의 돌과 오른쪽 기둥을 사용한다. 종료 코드와 함께 로그의 `MOTION_LAB end pass=1`을 확인한다.
- 그래픽 확인에는 `-nullrhi` 대신 `-RenderOffscreen -windowed -ResX=1280 -ResY=720 -ForceRes -benchmark -deterministic -fps=60`을 쓴다. `Saved/Motion*.png`에 접촉 전후와 보행, 충돌, 회복 프레임이 남는다.
- 검증 장면의 89개 뼈 골격과 전용 검투사의 65개 뼈 골격은 다르다. 공유 계산의 확인 범위는 지면 접촉과 어깨 반응이다. 전용 장비·절단·래그돌·얼굴과 최종 조명은 개발 자료가 있는 PC에서 `-ArenaInjury`와 실제 플레이로 추가 확인한다.
