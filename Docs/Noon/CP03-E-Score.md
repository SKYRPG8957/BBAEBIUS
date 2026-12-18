# CP03-E-SCORE · 모래 위의 일곱 걸음

[#46 작곡](https://github.com/SKYRPG8957/BBAEBIUS/issues/46) · [CP03 기준](https://github.com/SKYRPG8957/BBAEBIUS/commit/47570963b30c24857e96e66c627711c55bd570b336a55fb8c8345762c4145ade) · E가 악보와 드라이 신호, A가 장면 선택·폴리·덕킹을 맡는다.

## 음악과 청취

[책장](../PROLOGUE.md) Git LFS 원본을 OID와 대조한 뒤 2~10초의 저현, 70~82초의 높은 울림과 표지 소리를 들었다. 도입 4초의 82·165 Hz와 후반의 330·660 Hz가 잦아드는 간격, [입장곡](../../Source/BBAEBIUS/EntryMusic.h)의 라단조와 개방 5도를 참고했다. 원곡의 음표나 녹음을 채취하지 않았다.

**모래 위의 일곱 걸음**은 새로 쓴 레–라–시♭–미 / 솔–파–레의 응답 선율이다. 4분음표 96 BPM, 8분음표 15,000프레임이다. 7/8(3+2+2)과 5/8(3+2)은 각각 105,000과 75,000프레임이며 두 마디가 3.75초다. 보스는 높은 레–미♭에서 꺾어 내려온다. 대치는 첫 두 8분음표를 비우고 저음과 하프를 남긴다. 가까워지면 짧은 활·팀파니·테너·큰북, 우세하면 높은 현이 응답한다. 승리는 열린 5도와 높은 하프, 패배는 짧은 하강 후 정적이다. 회상은 약 0.45초 안에 끝나고 엔딩은 처음부터 무음이다.

무한은 서로 다른 32쌍의 음정·쉼표와 8가지 발음 시점, 독립된 다섯 현 패턴과 일곱 북 패턴을 쓴다. 64마디 120초 뒤에는 기존 음을 자르지 않고 다음 악절의 시작을 12쌍 옮긴다. 고정 근거리 120초를 전부 들었다. 초안의 반복적인 강박을 줄여 37.5~45초와 75초대, 101.25초대에 북 대신 하프가 받는다. 일반전과 보스도 승패 직후까지 듣고, 샘플 누락 시의 합성판을 따로 비교했다.

|팀용 48 kHz 스테레오|장면|샘플판 피크 / RMS dBFS|합성판 피크 / RMS dBFS|
|---|---|---|---|
|Duel-Victory.wav, 31.25초|대치 → 7.50초 일반 → 15초 근접 우세 → 26.25초 승리|−13.90 / −32.44|−16.30 / −33.11|
|Boss-Defeat.wav, 27.50초|보스 → 11.25초 열세 → 22.50초 패배 → 25.50초 회상 → 26.50초 무음|−14.61 / −31.02|−15.35 / −31.01|
|Endless.wav, 120초|같은 거리·우세에서 첫 64마디|−13.51 / −31.23|−14.24 / −31.81|

## A의 연결 지점

- `Sand::BattleScore`를 유지하고 결투 시작과 재시작 때 한 번 `score.reset(Duel.boutId)`를 호출한다. 타이틀·프롤로그·계약·나팔·숙소는 Silent, 조작 시작부터 Duel·Boss·Endless 중 하나를 전달한다. 보스 소개에 별도 나팔이 있다면 마지막 나팔 이후로 진입을 늦춘다. 승패는 다음 블록에서 바로 전환하고 예약 타격을 취소한다. 같은 승패를 계속 보내도 종지를 반복하지 않는다.
- `BattleScore::Input`은 scene, distance(m), advantage(민우 기준 −1~1), paused, muted 순서다. 거리 3.60/4.45 m와 7.35/8.20 m의 복귀 차이, 우세 ±0.30과 복귀 ±0.14를 마디 첫 프레임에만 본다. pause는 정지와 0 출력, mute는 시계 전진과 0 출력이다. Silent와 Ending은 잔향을 즉시 지운다. 엔딩 전용 Pump가 웨이브를 인수하면 기존 조기 반환을 유지하고 점유권이 바뀔 때 reset한다.
- 호출은 `score.render(dry, frames, in)`이다. dry는 2 × frames개의 int16_t, L/R 순서로 덮어쓴다. 폴리 렌더와 프레임 수를 맞추며 합산 전 부동소수점 또는 32비트로 늘린다. 중간 덕킹과 최종 리미터는 A의 영역이다. 샘플 판독이나 파일 I/O는 콜백 이전에 끝낸다. 별도 Windows 검사에서 일반 new와 new[] 호출을 세었다. 경로별 가변 27,000블록(144.25초) 모두 할당 0회, 동시 최대 16/24음, 누락 0회였다.
- 기존 `Source/Studio/Foley/Listen.cpp` 9초를 양쪽 1.0 배율로 드라이 신호와 합쳐 들었다. 일반전은 15초부터, 보스·무한은 시작부터 합산했다. 샘플 절대 피크 최대 15,465/32,767이다. 60 Hz의 N311·377·430 직후 120 ms에서 폴리 RMS가 곡보다 최소 6.4 dB 컸다. N302·368의 휘두름은 가장 불리한 경우 11.9 dB 작았다. 헛스윙 전후의 곡 감쇠와 복귀 시간을 먼저 들어 본다. 나팔·실제 음성·동시 피격은 팀 패키지에서 대조해야 한다. 약한 휘두름이 가려지면 믹스 승인 보류다.

## 재생과 권리

[Versilian Studios VSCO 2 Community Edition](https://versilian-studios.com/vsco-community/)의 CC0 공개판에서 [고정 원본](https://github.com/sgossner/VSCO-2-CE/tree/440300901dfe9275fd84e0b7763af1f8443ae62e) 23개만 채택했다. 포함된 VSCO 1 드럼 두 개도 같은 배포본에서 가져왔다. Git blob과 크기 대조 완료, 원본 합계 39,207,458바이트다. 모노 변환·앞 여백 보정·피크와 RMS 정렬·선율에 따른 피치 이동을 적용했다. 샘플 없이도 같은 악보를 연주하도록 현과 하프의 배음 분포를 근사하고 활의 위상·진동과 북의 감쇠를 합성했다. 팀 원곡·폴리 원본·WAV·뱅크·외부 실행 파일은 이 변경에 없다.

독립 검사를 아래처럼 먼저 빌드한다. `Saved` 아래에만 청취 파일을 만든다. 기본판은 `Saved/test-cp03_e_score --render Saved`로 바로 듣는다. 샘플판은 위 고정판을 별도 보관한 곳을 `$VSCO`로 지정하고 FFmpeg가 있는 PowerShell에서 실행한다.

```powershell
$names = @(
    'Strings/Cello Section/susvib/susvib_C1_v1_1.wav',
    'Strings/Cello Section/susvib/susvib_G1_v1_1.wav',
    'Strings/Cello Section/susvib/susvib_D2_v1_1.wav',
    'Strings/Cello Section/susvib/susvib_A2_v1_1.wav',
    'Strings/Cello Section/susvib/susvib_E3_v1_1.wav',
    'Strings/Solo Contrabass/SusNV/BKCtbss_SusNV_E0_v1_rr1.wav',
    'Strings/Solo Contrabass/SusNV/BKCtbss_SusNV_G0_v1_rr1.wav',
    'Strings/Solo Contrabass/SusNV/BKCtbss_SusNV_C1_v1_rr1.wav',
    'Strings/Solo Contrabass/SusNV/BKCtbss_SusNV_E1_v1_rr1.wav',
    'Strings/Cello Section/spic/spic_C1_v1_RR1.wav',
    'Strings/Cello Section/spic/spic_G1_v1_RR1.wav',
    'Strings/Cello Section/spic/spic_D2_v1_RR1.wav',
    'Strings/Cello Section/spic/spic_A2_v1_RR1.wav',
    'Strings/Cello Section/spic/spic_E3_v1_RR1.wav',
    'Strings/Viola Section/susvib/ViolaEns_susvib_G2_v1_1.wav',
    'Strings/Viola Section/susvib/ViolaEns_susvib_D3_v1_1.wav',
    'Strings/Viola Section/susvib/ViolaEns_susvib_A3_v1_1.wav',
    'Strings/Harp/KSHarp_C3_mf.wav',
    'Strings/Harp/KSHarp_G3_mf.wav',
    'Strings/Harp/KSHarp_D4_mf.wav',
    'Percussion/Timpani/Timpani2_Hit_v3_rr1_Sum.wav',
    'VSCO 1 Percussion/drums/tenor/tenor_lower/tenor_mf_1.wav',
    'VSCO 1 Percussion/drums/bass/bdrum_muted_mf_1.wav'
)
$stage = New-Item -ItemType Directory -Path Saved/ScoreTakes -Force
$listen = New-Item -ItemType Directory -Path Saved/ScoreListen -Force
for ($i=0; $i -lt $names.Count; $i++) {
    $wav = Join-Path $VSCO $names[$i]
    ffmpeg -loglevel error -y -i $wav -ar 48000 -ac 1 -f s16le (Join-Path $stage.FullName "$i.s16")
    if ($LASTEXITCODE) { throw $wav }
}
./Saved/test-cp03_e_score.exe --pack $stage.FullName Saved/Battle.bbs
./Saved/test-cp03_e_score.exe --render $listen.FullName Saved/Battle.bbs
```

`Battle.bbs`는 6,528,008바이트다. 이 PC의 FFmpeg 9.0.2 출력 SHA-256은 `9a8faaf68b6299fafaa5fdfaec991d10fcb31a35015c9386e52d378544e3c789`이다. 리샘플러에 따라 마지막 비트는 달라질 수 있다. 신뢰할 수 있는 팀 경로에서만 읽는다. 16비트 정렬된 little-endian 자료를 소유하고 `score.bind(samples, wordCount)`에 **바이트 수의 절반**을 전달한다. 수명 종료 전 `score.bind(nullptr,0)`으로 분리한다. 기본 합성판은 별도 파일이 필요 없다.

UE 5.9 Development의 기본·성능 우선에서 `-windowed -ForceRes -ResX=1920 -ResY=1080 -log`로 1전 대치와 접근, 4-1 기마, 보스 소개와 공격, 18전 승리·사망·무한 진입을 비교한다. 60fps 녹화의 시작·7.5초(N450)·15초(N900)·26.25초(N1575), 보스 22.5초(N1350), 무한 120초(N7200) 전후를 정상·0.25배로 듣는다. M·Esc·재시작과 승패 전환에서 음표 겹침, 큐 끊김, 할머니 대사 및 트림 침범을 확인한다. 자동 컷과 정상 조작은 구분한다.

## 재현과 검사 범위

```sh
mkdir -p Saved
c++ -std=c++17 -Wall -Wextra -Werror -O2 -UNDEBUG Tests/cp03_e_score.cpp -o Saved/test-cp03_e_score
Saved/test-cp03_e_score
```

Windows x64 Clang C++17에서 위 검사를 실행했다. 고정 CP03 원본의 구형 관중석 검사에서 `gallerySeatAngle`을 찾지 못한다. 별도 사본에 [A-CP4](https://github.com/SKYRPG8957/BBAEBIUS/commit/da957cffad55ae5abc9f70e9c8762a48f1e100f9737a91d34405becd583ed09b)의 `Tests/noon_a_cp4.cpp`와 `Tests/stand_silhouette.cpp` 두 파일만 대입하고 `bash Scripts/test.sh`로 C++ 126종, Python 5건 통과를 확인했다. 그 두 파일은 제출에 포함하지 않았다. UE 5.9 빌드·PIE·패키지 실기 검토 대기.
