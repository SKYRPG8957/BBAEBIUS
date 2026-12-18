# BBAEBIUS UE 5.9 작업 자료 1

[전체 이슈와 설치 안내](https://github.com/SKYRPG8957/BBAEBIUS/issues/1) · [모델·모션 FBX](https://github.com/SKYRPG8957/BBAEBIUS/tree/codex/studio-fbx)

같은 버전의 Studio.zip.000부터 Studio.zip.026까지 순서대로 결합하는 분할 ZIP입니다. Studio.json에 조각과 개별 파일의 SHA-256을 기록했습니다. 메인 코드와는 별도로 보관하세요. [설치 도구](https://github.com/SKYRPG8957/BBAEBIUS/blob/codex/neon-production/Scripts/Studio.py)가 검사와 설치를 수행합니다.

- UE용 Headland 156개, 생성 에셋 78개, 전장 데이터 6개, 표면 원본 15개를 포함합니다. UE 5.9 명령줄 에디터에서 uasset 234개를 읽어 오류와 경고가 없음을 확인했습니다.
- 민우 모델·모션, 경기장, 군마, 관중 자료를 편집하는 데 사용합니다. FBX와 GLB는 편집용 브랜치에 있습니다. 소스 재임포트 시에는 자신의 편집 파일을 직접 선택하세요. 원본 PC의 임포트 경로를 제거했습니다.
- 원본 사진, 플러그인, 실행 파일, 외부 도구와 개인 작업 폴더는 포함하지 않습니다. 일부 생성 재질을 처음부터 다시 만들려면 별도 원자료가 필요합니다.
- 추가 동작은 [CMU Graphics Lab](http://mocap.cs.cmu.edu/) 모션 데이터의 일부 구간을 게임용 관절과 시간축으로 변환했습니다. [변환 자료](https://github.com/Shriinivas/cmubvh/tree/3bc9c75c481ac6e622f3c378369b293d8de9be45).

## 제작 자료

민우의 원본 골격과 동작은 팀의 빼르세르크 Headland 제작 자료입니다. FBX와 UE 편집본은 BBAEBIUS 작업용입니다. 모델과 동작의 공개가 별도 재배포 라이선스를 부여하지는 않습니다.

군마 원본은 [vinish.dev의 War Horse](https://vinish.dev/free-3d-models/horses)이며 [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)입니다. 게임에서는 재질과 갈기, 기승 동작을 추가했습니다. [표면 자료 출처](https://github.com/SKYRPG8957/BBAEBIUS/blob/main/Docs/CAST.md)와 [충격 데이터 출처](https://github.com/SKYRPG8957/BBAEBIUS/blob/main/Docs/IMPACT.md)를 유지하세요.
