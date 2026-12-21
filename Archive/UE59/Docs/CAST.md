# 민우와 원형 경기장

Windows용 UE 5.9 빌드는 로컬 빼르세르크 프로젝트의 게임용 모델과 애니메이션을 사용한다. 사진, 원본 녹음, 원본 프로젝트 전체는 배포물에서 제외한다. 인물이 포함된 영상과 실행판 및 로컬 에셋을 공개하기 전에는 권한을 확인한다.

## 연기와 물리

- Littoral41의 SK_Minwoo와 Portrait24 골격을 사용한다. 민우의 머리카락에는 G_Portrait29를 머리 본에 부착한다. 머리카락 시뮬레이션은 끈다.
- 대기, 걷기, 조깅과 달리기는 Portrait24에서 가져왔다. 공격 3종, 방어, 구르기, 피격, 대시는 Littoral41에서 가져왔다. 전투 시계에 맞춰 공격의 접촉 구간을 재생하고 이전 자세에서 보간한다. 얼굴에는 깜박임과 호흡, 힘주기와 피격 표정을 적용한다.
- 상대는 공통 신체 골격에 개별 얼굴 메시와 피부·의상 변형을 적용한다. 얼굴 제작 과정은 [전장 자료](FIELD.md)에 정리했다. 다섯 명의 개별 스캔은 없다. 칼과 방패는 손 본, 방어구는 머리와 몸통, 팔다리 본에 붙인다. 검의 방향은 조준 부위와 동작 시간에 맞춰 보정한다.
- 전투 종료 시 쓰러지는 전투원의 15개 충돌체와 관절 14개로 구성한 Chaos 래그돌에 타격 방향의 충격량을 전달한다. 쓰러진 인물의 검과 방패는 별도의 강체로 떨어진다. 부위 상실은 본의 가시성, 전투 제약과 입자, 체온 변화에 연결된다. 분리된 부위는 같은 메시에서 직전 프레임의 관절 자세를 사용하며 부착한 장비와 함께 독립 강체로 움직인다. 정밀한 피부 단면이나 분리된 각 손가락의 독립 물리까지 처리하지는 않는다.
- 원형 석조 회랑과 좌석, 휘장, 무기와 갑옷은 C++에서 생성한다. 스캔된 암석, 식생과 지면에는 빼르세르크 환경 에셋을 쓴다. 조명은 Lumen, 가상 섀도 맵과 볼류메트릭 안개를 이용한다. 불꽃과 먼지는 카메라 방향을 향하는 입자로 그린다.

## 빌드 자료의 범위

Scripts/StageCast.py는 원본의 Content/Headland에서 필요한 uasset만 원래 경로에 복사하고 SHA-256을 대조한다. 원본을 수정하지 않는다. 현재 156개 파일이다. 복사한 파일이 다른 버전과 충돌하면 중단한다. 원본 프로젝트가 갱신되면 별도 폴더에서 재검증한다. 생성된 재질은 Content/Python/init_unreal.py에서 만든다. 이 폴더들과 빼르세르크 에셋은 Git에서 제외한다.

## 환경 자료

빼르세르크 Headland의 제작 자료에 명시된 Poly Haven CC0 자료 중 이번 게임에서 참조하는 표면과 배경의 원작자를 아래에 기록했다.

- [boulder_01](https://polyhaven.com/a/boulder_01) — Rico Cilliers
- [coast_land_rocks_02](https://polyhaven.com/a/coast_land_rocks_02) — Rob Tuytel, Rico Cilliers
- [coast_rocks_01](https://polyhaven.com/a/coast_rocks_01) — Rob Tuytel, Rico Cilliers
- [coast_sand_03](https://polyhaven.com/a/coast_sand_03) — Rob Tuytel
- [coastal_cliff_02](https://polyhaven.com/a/coastal_cliff_02) — Rob Tuytel
- [dark_rock_02](https://polyhaven.com/a/dark_rock_02) — Amal Kumar
- [denim_fabric_05](https://polyhaven.com/a/denim_fabric_05) — colormass, Rico Cilliers
- [fern_02](https://polyhaven.com/a/fern_02) — Rob Tuytel, Rico Cilliers
- [forest_leaves_04](https://polyhaven.com/a/forest_leaves_04) — Rob Tuytel
- [grass_bermuda_01](https://polyhaven.com/a/grass_bermuda_01) — Rico Cilliers
- [grass_medium_01](https://polyhaven.com/a/grass_medium_01) — Rob Tuytel, Rico Cilliers
- [grass_medium_02](https://polyhaven.com/a/grass_medium_02) — Rico Cilliers
- [green_metal_rust](https://polyhaven.com/a/green_metal_rust) — Rob Tuytel
- [japanese_stone_wall](https://polyhaven.com/a/japanese_stone_wall) — Rico Cilliers, Charlotte Baglioni, Dario Barresi
- [mud_forest](https://polyhaven.com/a/mud_forest) — eye-candy.xyz
- [namaqualand_boulder_02](https://polyhaven.com/a/namaqualand_boulder_02) — Greg Zaal, Rico Cilliers
- [pine_tree_01](https://polyhaven.com/a/pine_tree_01) — Rob Tuytel, Rico Cilliers
- [rock_moss_set_01](https://polyhaven.com/a/rock_moss_set_01) — Kless Gyzen
- [rock_moss_set_02](https://polyhaven.com/a/rock_moss_set_02) — Kless Gyzen
- [rough_linen](https://polyhaven.com/a/rough_linen) — colormass, Rico Cilliers
- [rusty_metal_03](https://polyhaven.com/a/rusty_metal_03) — Amal Kumar
- [seaside_rock](https://polyhaven.com/a/seaside_rock) — Dimitrios Savva
- [weathered_brown_planks](https://polyhaven.com/a/weathered_brown_planks) — Dimitrios Savva, Rico Cilliers
