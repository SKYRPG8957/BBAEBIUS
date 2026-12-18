# B 본체 · 상인의 손과 상품 이송

[작업 #36](https://github.com/SKYRPG8957/BBAEBIUS/issues/36) · CP03 `47570963b30c` → `codex/cp03-b-merchant`. `FArmoryScene::Build/Frame/Close`만 기존처럼 호출한다. A가 통합 후 실기 판정한다. 입장·대화·상품 ID·결제·숙박 코드는 유지했다.

## 손과 가림막

- 원본은 형상으로 만든 손 두 개가 쟁반 옆을 짚었다. Bed로 직접 자르는 검수 장면에서는 이전 `reach`가 1이라 손·상품이 남았다. `Approach`부터 `Withdraw`까지만 상인을 그린다. 가림막을 닫은 사이에 상품을 교체한다.
- `/Game/Headland/Cast/Littoral41/SK_Minwoo`의 실제 양손과 손톱, `ClaspR/L` 변형, `Cast/Portrait24/A_Minwoo_idle`의 어깨 호흡과 팔의 비틀림을 사용한다. 전용 인스턴스에서 얼굴과 복식 등을 숨긴다. 기존 계약 인장의 손 로컬 X축 규약을 따른다. 손가락별 본이 없는 리그다. 상완·전완은 길이 310.3 / 316.3 mm의 두 관절 역운동학으로 맞추고 손가락은 양손을 독립적으로 편다. 별도 손가락 캡처나 압력 센서 자료는 사용하지 않았다.
- 손잡이 반지름은 14.016 mm다. 오른손이 먼저 밀고 왼손 엄지가 더 오래 받친다. 구매 때 힘을 빼고 손을 편 뒤 빈 쟁반을 다시 쥔다. 금액 부족 때 오른손만 물리고, 취소 때는 바로 회수한다. 중간 입력에도 직전 손목 회전과 쥠의 변화량에 제한을 둔다.
- 손목 보호대의 가죽과 청동은 `M_Patina`의 금속도·거칠기를 구분했다. 팔꿈치를 따라가는 소매에는 `M_ClothShade`의 섬유·주름과 안쪽 그늘을, 손에는 `M_SkinShade`를 쓴다. 두 손잡이와 받침을 쟁반에 맞췄다. 철퇴는 머리가 왼손을 가리지 않게 108 mm 옮겼다. 검·철퇴를 들어 올릴 때만 받침 정점에서 상품 이동을 상쇄한다.
- 2100×900 창에서 앞선 컷의 화면비 제약으로 가운데 1600×900만 렌더되었다. 상점에서 실제 뷰포트에 수평 시야를 맞추고, 퇴장 시 이전 제약을 복원한다. 전투 카메라와 입력은 건드리지 않는다.

## 자산과 재현

캐릭터·재질·모션 출처는 사용자가 제공한 빼르세르크 팀 제작 자료의 기존 팀용 리소스이다. 같은 스켈레톤이므로 외부 리타기팅이 없다. 이 저장소에는 소스와 검사, 인계만 싣는다. 원본 제작물과 캡처는 팀 전용이며 제3자 재배포 권한을 부여하지 않는다. `SK_Minwoo`와 모션은 기존 `Island` 필수 의존성이다. 누락되면 `StageCast.py`와 프로젝트 에셋 검사를 거쳐 다시 쿠킹한다. 원본의 `ClaspR/L`, 피부·손톱 슬롯, 양쪽 `upperarm`, `lowerarm`, `hand`가 필요하다. 재질 생성은 기존 `BuildGallery.py`를 쓴다.

구조 참고는 UE의 [두 관절 IK](https://dev.epicgames.com/documentation/en-us/unreal-engine/animation-blueprint-two-bone-ik-in-unreal-engine), [모프 타깃](https://dev.epicgames.com/documentation/en-us/unreal-engine/fbx-morph-target-pipeline-in-unreal-engine), [접촉 그림자](https://dev.epicgames.com/documentation/en-us/unreal-engine/contact-shadows-in-unreal-engine)와 [중세 팔 리그의 소매 전환 예](https://www.fab.com/listings/02377bda-f350-49ce-84a2-16c6be93616a)다. 외부 모델·플러그인·원본 파일은 추가하지 않았다.

```sh
c++ -std=c++17 -Wall -Wextra -Werror -O2 -UNDEBUG Tests/cp03_b_merchant.cpp -o Saved/check-merchant
Saved/check-merchant
bash Scripts/test.sh
```

- CP03 가시성 식은 `-DCP03_MERCHANT_REFERENCE`로 재현하면 Bed에서 실패한다. 현행은 30/60/120 Hz마다 상품 5개 주문, 교환 도중 취소·재접근, 잔액 부족, 1회 지급, 기상·퇴장을 통과했다. 표본 최대 손목 속도는 2.57 / 2.93 / 2.96 m/s다.
- 교환·거절 도중 모든 취소 시점을 따로 훑었다. 240 Hz에서 하중이 한 프레임에 사라진 경우 팔꿈치 최대 속도가 4.60 m/s여서 하중 변화도 초당 10으로 제한했다. 수정 후 30 / 60 / 120 / 240 Hz의 최대 속도는 2.12 / 2.12 / 2.17 / 2.20 m/s다. 아래 영상과 비용은 이 마지막 제한 직전이다. 같은 60 Hz 검증 입력에서 1,322개 좌우 표본의 하중 차이는 최대 4×10⁻⁹였다.
- 원본 좌우 손목 가중치 93% 초과 삼각형을 손 로컬 단면에 투영했다. 완전히 쥔 자세에서 엄지·손바닥·나머지 손가락과 손잡이의 계산상 간격은 0.002~0.018 mm다. 101개 열림 표본에서 마지막 최소 간격은 44.79 mm였다. 상품 정점과 손잡이·기둥의 표본 여유는 최소 71.61 mm다. 이는 정적 기하 추정치다. GPU 보간과 피부 변형을 포함한 실측 정밀도를 뜻하지 않는다.
- UE 5.9 Win64 Development, D3D12, `-NoSound -RenderOffscreen -ForceRes -UseFixedTimeStep -FPS=60`에서 검수했다. `-ArenaNoonCheck`의 Goods와 Bed, [#41 실제 이동 입력](https://github.com/SKYRPG8957/BBAEBIUS/issues/41#issuecomment-7848906690)으로 대조한다. CP03의 기본 `-ArenaShopTest`는 결제 후 침대를 건너뛰고 문으로 가기 때문에 종료 코드 0이어도 실패한다. 상인 제출에는 공용 검사기 수정을 넣지 않았다.
- 별도 로컬 검사에서는 첫 전투 종료만 유도했다. 상점 내부부터는 키 입력으로 N184 검 → N248 철퇴 → N269 잔액 부족 → N356 흉갑 → N411 방패 → N468 장창 → N478 취소 → N540 재진입 → N667 검 구입 → N722 15금화 → N742 들어 올리기 → N823 회수 완료 → N897 침대 → N965 아침 건너뛰기 → N1112 출구 → N1136 2전에 검 강화 1회가 남는지 본다. 일반 진행으로 전투를 직접 이긴 결과와 구분한다.

## 호환 검사와 성능

- CP03 단독의 `Tests/stand_silhouette.cpp:74`는 폐기된 12열 API를 참조한다. A의 [42열 검사 보정](https://github.com/SKYRPG8957/BBAEBIUS/commit/da957cffad55ae5abc9f70e9c8762a48f1e100f9737a91d34405becd583ed09b)을 적용한 임시 사본에서 C++ 126개, Python 5개가 통과했다. MinGW 15.1에서 기존 `Tests/frame_history.cpp` 한 파일만 `-fno-inline-small-functions`를 추가했다. 팀의 검사 파일은 변경하지 않았다. 엔진 없이 실행하는 E03b와 E05b도 상품 정점 수·이동·조명·해제를 검사한다. 스켈레탈 메시·렌더러·렌즈 제약은 엔진 실행에서 검사한다.
- 시각 검수는 1600×900 DLSS Quality와 2100×900 Fast에서 각 50장과 진입~퇴장 재생으로 진행했다. 별도 영상은 60 Hz에서 두 프레임마다 저장한 30 fps, 정속과 선택 구간 1/4속이다. 무기 받침의 고정 방식을 정리하기 전후에 같은 들어 올리기·회수 장면을 비교했다. 정속 비교 영상은 원본과 수정본을 같은 527개 프레임으로 맞췄다. 공개 브랜치에는 영상과 원본을 넣지 않았다.

### 프레임 시간

i7-14700KF / RTX 4080. 동일 입력에서 화면 저장 없이 `-csvCaptureFrames=1160 -csvNoProcessingThread`의 CSV 0부터 센 290~935 구간을 비교했다. 1600×900은 각각 3회, 총 1,938프레임이다. 아래 값은 ms이며 중앙값과 95백분위수다. 스레드와 GPU는 겹쳐 실행된다.

| 설정 | 전체 프레임 | 게임 스레드 | GPU |
| --- | ---: | ---: | ---: |
| CP03 1600×900 Quality | 8.478 / 10.919 | 4.186 / 5.744 | 5.509 / 6.767 |
| B 1600×900 Quality | 7.698 / 9.689 | 3.000 / 3.974 | 6.526 / 8.546 |
| CP03 2100×900 Fast | 7.761 / 10.089 | 4.293 / 5.776 | 4.023 / 5.281 |
| B 2100×900 Fast | 6.727 / 8.771 | 2.860 / 3.910 | 6.003 / 7.426 |

1600×900의 회차별 프레임 중앙값은 8.33, 8.67, 8.39에서 7.20, 7.78, 8.07로 변했다. 매 프레임 손 형상을 다시 만들던 작업이 줄었고 GPU 중앙값은 약 1.02 ms 증가했다. Fast는 각각 1회 646프레임이다. 기존 21:9 창은 검은 여백이 있었으므로 렌더된 픽셀 수가 다르다. 프레임 캡처나 스피커 재생 비용, RTX 4060 실측은 이 표에 포함되지 않는다.

### 최종 재검사와 통합 요청

- UE 5.9.0 Win64 Development 최종 빌드에 기존 로컬 CP01 패키지의 팀 전용 쿠킹 자료를 사용했다. CP03 기준 C++를 실행한 결과이며, 전체 CP03 배포본을 다시 쿠킹한 결과와는 구분한다. 기존 무대의 야외 깃발 바람 재질은 이 자료에 없다. 상점은 기존 캐스트·재질에만 의존한다.
- `-ArenaNoonCheck -ArenaDLSSQuality -ResX=1600 -ResY=900`, `-ArenaNoonCheck -ArenaNoDLSS -ResX=2100 -ResY=900`에서 각각 `Tests/noon_a_ed.py`의 전환 5건 및 서로 다른 7장 통과. 후자는 TSR 72%를 확인했다. `-ArenaTeamTest -ArenaFast -ResX=1280 -ResY=720`은 12장과 `ARENA_TEAM_END failures=0`이다.
- 공용 `-ArenaShopTest`의 원본·최종 로그는 모두 지급 427, 회수 531, 문 674 통과 후 1623에서 `timeout` 및 `fresh_screenshots` 두 실패, 캡처 10장이다. A는 [숙박 입력](https://github.com/SKYRPG8957/BBAEBIUS/issues/41#issuecomment-7848906690)을 연결하고 실제 패키지의 상품 교환, 관절과 소매 경계, 양쪽 화면비, 오디오를 확인해 달라. 판정 대기는 #36에서 해제한다.
