# 피해와 낙상 데이터

게임에서 전투가 끝나는 이유는 전투 불능, 치명타, 출혈에 따른 뒤늦은 쓰러짐으로 나뉜다. 체력은 전투를 계속할 수 있는 게임 수치다. 수치가 0이 되어도 전투 불능으로 처리되는 경우가 있다. 실제 의학적 예측이나 응급 판단에 사용할 수 없다.

## 어떤 자료를 썼나

- 제공된 자료에서 변환한 `Balance.inl`은 검 베기·찌르기, 둔기 휘두르기·강공격, 방패 밀기, 넘어뜨리기, 그물의 7행에 방어·일반·균형 붕괴 3열을 둔다. 원본 변환기는 ZIP 안의 `game_only.csv`에서 fictional 표기만 읽는다. 체력과 방어력 손실, 지속 시간이 들어 있다. 현 작업 경로에서 원본 ZIP은 찾지 못했다. 다른 시트의 존재는 확인할 수 없었다.
- [CPSC NEISS](https://www.cpsc.gov/Research--Statistics/NEISS-Injury-Data) [코딩 매뉴얼](https://www.cpsc.gov/s3fs-public/January-2024-NEISS-CPSC-only-Coding-Manual_0.pdf)과 [Layered Labs 통합본](https://huggingface.co/datasets/Layered-Labs/neiss-injury-data)을 사용했다. 2005–2024년 응급실 표본 7,326,429행에서 연도·주 진단·주 부위·최종 처분만 읽었다. 결측은 해당 집계에서 빠진다. 원자료에 있는 서술문과 개인 특성은 읽지 않는다. 미국 전역의 발생 건수로 환산하지 않았다.
- [IPqM-Fall](https://doi.org/10.5281/zenodo.12760391)에서 가슴 가속도와 각속도를 읽었다. Leandro M. B. Soares, Pablo Rangel, Gustavo Venturini, Jonathan Oliveira, José Gomes, Eduardo Bezerra, Diego Brandão의 자료를 [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)에 따라 집계하고 동작 타이밍으로 변환했다.
- [NHTSA CRSS](https://www.nhtsa.gov/crash-data-systems/crash-report-sampling-system) 2023년 122,388행과 [FARS](https://www.nhtsa.gov/file-downloads?p=nhtsa%2Fdownloads%2FFARS%2F2023%2FNational%2F) 2023년 92,768행의 person.csv로 상태 분류를 별도 검사했다. CRSS는 경찰에 신고된 사고 표본이고 FARS는 사망자가 발생한 사고에 한정된다. 두 자료를 합산하지 않는다. 현장 사망이라는 분류도 즉사 시점을 알려주지 않는다.
- [CDC WISQARS](https://wisqars.cdc.gov/reports/nonfatal/)의 사망과 비사망 자료는 출처가 다르다. 두 숫자의 비로 게임 확률을 계산하지 않았다. [ACS TQP](https://www.facs.org/media/0uwifjpq/tqp-puf-user-manual-2025.pdf)와 [KFall](https://sites.google.com/view/kfalldataset)은 별도 승인이 필요해 원자료를 사용하지 않았다.

## 집계에서 전투까지

`Scripts/ImpactData.py`가 `Response.inl`을 만든다. NEISS에서 8진단군과 4부위군의 조합마다 귀가·전원·입원·관찰·사망이 최소 3개 연도에 등장했는지를 각각 한 비트로 저장했다. 0은 자료가 부족하다는 뜻일 수도 있다. 이 표는 임상적 위험도 순위나 확률을 담지 않는다. 사망 코드는 내원 전과 입원 이후를 포함하고, 관찰 기록으로는 즉사 여부를 판별할 수 없다. 게임 속 넘어짐, 그립 약화, 일시적인 이동 제한과 종료 연출의 후보를 고를 때 이 표를 참고한다. 실제 어느 때 전투가 끝나는지는 기존 게임 수치와 누적 상태로 정한다. 심한 머리 분리 등은 게임에 명시된 고정 규칙이다.

낙상은 15인의 모의 동작을 대상으로 했다. 가속도 크기의 최대값 주변에서 각속도 크기를 25ms 구간으로 묶고 중앙값을 평활화했다. 회전이 활발한 구간의 시작·끝을 추정하여 방향별 중앙값과 사분위 범위를 구했다. 영상으로 표시한 바닥 접촉 시점과는 차이가 있을 수 있다. 앞구르기 117회, 앞으로 75회, 뒤로 168회, 옆으로 108회로 중복 없이 468회다. FALL_4가 없어 FALL_5의 시간을 좌우 반사했고, 문서에 없는 FALL_6는 제외했다. 센서가 얻지 못한 관절의 자세는 애니메이션과 역운동학으로 보완했다.

`Duel.h`에서 두 전투원은 같은 충격 처리를 쓴다. 출혈 속도를 숙련도로 바꾸지 않는다. 숙련도는 기상과 포복 중 공격 가능 여부에 영향을 준다. `Response.h`의 궤적 검사는 넘어지는 동안 칼날의 시작과 끝을 양발 소켓의 이동에 상대적으로 보간한다. 둔기, 회피, 기마, 정지한 칼, 중복 접촉을 제외한다. 일반 공격은 거리·방향·조준 부위 판정이다. 조직 절개를 해석하는 연속체 시뮬레이션은 없다. 전투 종료 때 15개 물리 바디가 Chaos로 넘어간다.

## 재생성

빌드에는 집계표만 필요하다. 원본은 저장소 밖에 둔다. Python 3.11에서 numpy, pandas, pyarrow를 설치하고 통합본 neiss_all.parquet를 neiss.parquet로, IPqM-Fall.zip을 falls.zip으로 저장한다. `python Scripts/ImpactData.py 자료폴더`로 다시 생성한다. 압축 파일에서 가슴 센서만 읽는다. 2023년 CRSS2023CSV.zip과 FARS2023NationalCSV.zip은 별도로 `python Scripts/CheckOutcomes.py 자료폴더`로 검사한다. 마지막으로 `bash Scripts/test.sh`를 실행한다.


## 전장 회귀 검사

`Tests/campaign.cpp`는 30·60·120Hz와 두 난이도에서 매번 100개 시드를 사용한다. 승리할 때마다 장비를 고르고 후반에는 말을 탄다. 선택하는 조준 부위, 상대의 의사 결정, 날씨와 무기 입력에 변화를 준다. 경기마다 240초 한도로 무한 대기, 상태 누락, 장외 이동, 행동 불능 뒤 공격과 재시작을 검사한다. 별도의 `Tests/stress.cpp`는 축소된 전투장 600회를 검사한다.

전장 600회의 마지막 결투 결과는 전투 불능 106회, 치명타 415회, 출혈로 늦게 쓰러진 경우 79회였다. 특정 자동 조작 패턴의 게임 결과다. 포복 공격은 여러 프레임 지속되므로 로그에 나오는 crawl_attack_frames는 독립 시도 횟수가 아니다. 훈련 모드의 입력 빈도와 판정 시점은 프레임률에 따라 조금 달라지며, 결과가 완전히 동일한 결정론적 리플레이를 보장하지 않는다.
