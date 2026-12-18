# CP03-E-DINER-FIT · 식사 배역과 튜닉, 입술·손목 재정렬

[#35 재촬영 지적](https://github.com/SKYRPG8957/BBAEBIUS/issues/35#issuecomment-7849422238)에 따라 [e6469730dd52](https://github.com/Leewonho-Willi/BBAEBIUS/commit/e6469730dd52984389c16d902942ba2f991712cb1ce57e2e9e9e9cc64bed441e) 위에 놓는다. 기존 통합본에 이 후속 커밋 한 개만 취한다. `Ending.Frame` 호출과 영화 시간, 게임 배우의 장비·표정은 유지한다.

## 배역과 사용 경로

- [배역 설명](../FIELD.md)과 `Scripts/SculptFaces.py`, `Portrait.inl`, `Performer.inl`의 여섯 배역을 대조했다. 식사 배우는 팀의 3번 배역 `FPortrait::For(3)`, `Content/Field/Heads.bin`, `M_Cast`를 사용한다. 민우 원래의 얼굴·모발, 5번 왕의 왕관과 장신구는 쓰지 않는다. 별도 수염 리그가 없어 팀의 `Court::Head::hair`를 같은 배역 두피에 맞추고 관자놀이를 희게 했다. 짧은 턱수염의 뿌리는 볼과 턱의 삼각형 안에 고정된다.
- 기존 팀 내부 게임 사용 범위에서 `SK_Minwoo` 전신·`A_Minwoo_idle` 0.42초와 `ClaspR`를 유지한다. `Skin`, `Face`의 승모근, `Nails`만 남겨 목과 어깨 피부를 보존하고 모든 LOD에서 나머지 슬롯을 숨긴다. 원본 머리를 축소하기 전에 실제 머리 변환을 복사한다. `FCombatThroat::Bind`로 턱과 목을 잇고 표정·눈꺼풀·수염을 같은 입과 턱에 맞춘다. 손에는 이전과 같은 네 개의 그립·손가락 곡선만 적용한다.
- `RoyalCloth::sleeveGoals`와 `Panel`을 재사용한다. 목둘레에서 무릎까지 한 겹으로 이어지는 낡은 갈색 튜닉에 양 소매의 첫 열을 직접 봉합한다. 앉은 양쪽 무릎과 회전한 어깨를 매번 읽는다. 옷 13,728 정점과 입·목 갱신은 화면 비용 실측이 필요하다. 머리카락은 장면을 열 때만 만든다. 외부 자산·원본·캡처를 추가하지 않았다. 필수 전신·머리 데이터나 표면·목 연결이 없으면 식사 배우를 빼고 무대·자막을 유지한다.

## 식사와 확인값

입술 13·14번에 적용한 변형 정점 사이에서 56% 지점을 읽는다. 어깨부터 팔 길이를 다시 재고 숟가락 축과 손목을 함께 푼다. 국물을 뜰 때 손잡이를 세우고 입에 닿을 때 눕힌다. 삼킨 후에는 테두리 위에서 숟가락을 몸 쪽으로 가져와 트림 중에도 팔이 닿는다.

합성 얼굴 세 크기, 30·60·120 Hz, 정속·¼속·정방향·역순 75,636 표본에서 접촉 2,160회. 실제 생성한 숟가락 정점과 가상 입술 사이 최대 0.001 mm 미만, 손목 굴절 최대 7.01°, 손 속도 최고 0.69 m/s, 테두리 최소 여유 29 mm. 두 구도에서 검사한 주요 지점의 최소 화면 여백 21.1%, 입술 시선과 손·팔 표본 최단거리 189 mm. 별도 모의 컴포넌트로 10,320프레임과 해제를 확인하고 옷과 숟가락의 전면·측면 투영을 대조했다. 실기 피부·재질·가림의 판정은 남아 있다. #46·#40 사망·B #36 상인까지 별도 사본에 합친 경우 C++ 130종과 Python 5건 통과.

## A 재촬영

1. UE 5.9 Development에서 `-ArenaNoonCheck -UseFixedTimeStep -FPS=60 -windowed -ForceRes -ResX=1600 -ResY=900`으로 실행한다. 같은 설정에 `-ArenaDinerSide`만 추가해 한 번 더 실행한다. 1920×1080과 2520×1080, 기본·성능 우선에서 같은 시점으로 비교한다. 새 옵션은 비배송 빌드의 식사·배 대사 구도만 바꾼다.
2. N365 Ending에서 민우를 확인하고 N388 이후 N412 Supper 전후, N453 Plea, N488 정리를 본다. `E_DINER`의 `portrait=3 lip_vertices=13,14`, `grip_mm`, `lip_mm`, `wrist_deg`, `side`를 대조한다. 10.4초로 뛰는 QA 경로에서는 뜨는 구간을 생략한다. 정상 엔딩에서 9.45~9.65초 담기, 10.4초 들기, **10.81~11.15초 입술**, 11.31초 삼키기, 12.22초 거두기, 13.15~17.06초 배, 17.60초 트림, 18.6초 호흡을 정속과 ¼속으로 각각 본다.
3. 눈·목 봉합선·잔여 민소매·반바지·손가락·턱수염·가슴 및 허벅지 관통과 손목, 손잡이·입술 접점을 영상으로 판정한다. 빨리 넘기기·재진입 후 잔존물도 확인한다. 원본과 실촬영은 팀 전용으로 유지한다.

## 재현과 검사 범위

```sh
mkdir -p Saved
c++ -std=c++17 -Wall -Wextra -Werror -O2 -UNDEBUG Tests/cp03_e_diner_fit.cpp -o Saved/test-cp03_e_diner_fit
Saved/test-cp03_e_diner_fit
```

Windows x64 Clang C++17에서 위 검사를 실행했다. 고정 CP03 원본의 구형 관중석 검사에서 `gallerySeatAngle`을 찾지 못한다. 별도 사본에 [A-CP4](https://github.com/SKYRPG8957/BBAEBIUS/commit/da957cffad55ae5abc9f70e9c8762a48f1e100f9737a91d34405becd583ed09b)의 `Tests/noon_a_cp4.cpp`와 `Tests/stand_silhouette.cpp` 두 파일만 대입하고 `bash Scripts/test.sh`로 C++ 127종, Python 5건 통과를 확인했다. 그 두 파일은 제출에 포함하지 않았다. UE 5.9 빌드·PIE·패키지 실기 검토 대기.
