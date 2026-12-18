# A · #50 관중 녹음 준비

경기장 원경, 가까운 목소리, 박수를 구분한다. 팀이 CC0를 확인한 다음 다섯 개의 미리 듣기 MP3만 사용한다. 링크는 출처 표기용이며 도구는 다운로드하지 않는다. 파일을 작업자가 로컬에서 확보해 `Saved/StandAudio/<번호>.mp3`로 넣는다. 다른 인코딩이나 원본 WAV는 해시가 달라진다. 소스 확인을 건너뛰거나 다른 파일에 편집 시간을 그대로 적용하지 않는다.

| CC0 출처 | 검수한 MP3의 SHA-256 |
| --- | --- |
| [itmightgetloud, 829453](https://freesound.org/people/itmightgetloud/sounds/829453/) | `71acd26f6bccdacb1c30d4cb299ff400917dec2856adc3c9414a8609d04acfdc` |
| [craigsmith, 486203](https://freesound.org/people/craigsmith/sounds/486203/) | `ada1f0e4674c3ce824287e535a9e30a01d7f5c6af1e437d35f42298b93059ecf` |
| [NeoSpica, 504621](https://freesound.org/people/NeoSpica/sounds/504621/) | `f50512b9c3ab549220bf3fcf68033a617befbd2e86296ab08c473bc91606a2e7` |
| [cognito perceptu, 57587](https://freesound.org/people/cognito%20perceptu/sounds/57587/) | `a0ea664b28c787822381c10eddbc77a220ab66e89b312536775c92d9313fbd26` |
| [NobodyYouKnowOf, 410868](https://freesound.org/people/NobodyYouKnowOf/sounds/410868/) | `1a9bff552c657a8cb0f0c67abb7e81a4bd2b39619be4cce0fa35de2848f1a081` |

## 재현

```powershell
python -B Scripts/StandSound.py --source Saved/StandAudio --output Saved/Stand.bsc --audition Saved/StandTakes.wav --ffmpeg <local-ffmpeg.exe>
python -B Tests/stand_sound.py Saved/Stand.bsc
```

Python 3.9 이상과 로컬 ffmpeg가 필요하다. 은행 파일 인수 없이 테스트하면 합성, 입력 보호, 파이프 제한, 손상 검사만 실행한다. ffmpeg는 검증한 바이트를 표준 입력에서 MP3로만 읽는다. 출력은 원본 폴더 밖에 임시 생성해 교체한다. 검수 중 잘못된 입력이나 디코드 실패가 있으면 기존 은행 파일을 유지한다. 원본 MP3, TXT, 결과 BSC와 WAV는 팀 전용으로 둔다.

## 편집 원칙과 파일 구성

- `GROUPS`에 번호, 시작·종료 초, 저역통과 필터 주파수를 기록했다. 원본을 직접 듣고 알아들을 수 있는 현대 구호, 강한 휘슬, 긴 정적을 피했다. 약한 관중 소음은 남는다. 특히 야유의 낮은 모음 두 부분은 저역통과를 두 번 적용해 뒤쪽 말소리를 줄였다.
- 여섯 종류의 반응과 웅성임을 합쳐 총 16개다. 짧은 함성 3개, 긴 환호 2개, 항의 3개, 낮은 야유 2개, 가까운 탄성 2개, 박수 2개, 웅성임 2개 순서다. 전체 미리 듣기에서는 각 구간 사이에 0.2초 무음을 넣었다.
- 24kHz 모노 PCM16으로 변환하고 DC 제거, 구간별 RMS 보정, 피크 제한, 양끝 페이드를 적용한다. 내부의 크고 작은 소리와 함성의 고조는 유지한다. 재생 장치의 48kHz 스테레오 변환은 `StandSound.h` 담당이다.
- 리틀엔디언 16바이트 헤더는 `<4sHHII` 순으로 `BSC1`, 24000, 클립 수, 나머지 바이트 수, 나머지 바이트에 대한 FNV-1a 32비트다. 이후 각 클립은 `<HHI`로 분류 0~6, 분류별 순번 0~3, 프레임 수를 담고 즉시 샘플이 이어진다. 분류마다 2~4개이며 각 0.25~6초, 최종 파일은 8MiB 이하다.
- 이 작업의 검수본은 1,432,224바이트이며 SHA-256은 `851c1be1bd8db7ad86c4e55b5eedfe13e08ae656a986d3c12687f461323d15a3`이다. 다른 디코더와 필터 버전에서는 PCM 반올림이 달라질 수 있어 원천 파일 해시와 실제 청취를 함께 확인한다.
