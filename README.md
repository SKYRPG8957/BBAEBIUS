# BBAEBIUS 모델과 모션 편집본 1

[작업 요청과 검증 기준](https://github.com/SKYRPG8957/BBAEBIUS/issues/1)

- ArtSource/Minwoo/Littoral41 에 전투용 SK_Minwoo.fbx와 공격·방어·피격 등 모션 15개가 있습니다.
- ArtSource/Minwoo/Portrait24 에 기본 SK_Minwoo.fbx와 대기·걷기·조깅·달리기 4개가 있습니다.
- ArtSource/Warhorse.glb 에 군마가 있습니다.

UE 5.9에서 내보낸 FBX입니다. Blender 5.2의 빈 장면에서 모델 두 개의 스킨과 64개 뼈, 각 애니메이션의 재생 구간을 확인했습니다. 동작 파일에는 메시가 없습니다. 같은 폴더의 모델을 가져온 뒤 동작을 별도로 가져와 모델의 뼈대에 액션을 연결하세요. 원본 뼈 이름과 계층, 기준 자세를 보존하고 새 이름으로 저장하세요. FBX에는 UE의 피부 셰이더와 헤어가 포함되지 않습니다.

```sh
git clone --single-branch --branch codex/studio-fbx https://github.com/SKYRPG8957/BBAEBIUS.git arena-fbx
```

Studio.json의 SHA-256으로 파일을 확인하세요. 데이터 브랜치를 main에 병합하지 않습니다. 작업 요청에 이슈 번호와 바꿀 에셋을 적고, 결과는 이슈별 새 브랜치에 제출하세요.

## 제작 자료

민우의 원본 골격과 동작은 팀의 빼르세르크 Headland 제작 자료입니다. FBX와 UE 편집본은 BBAEBIUS 작업용입니다. 모델과 동작의 공개가 별도 재배포 라이선스를 부여하지는 않습니다.

군마 원본은 [vinish.dev의 War Horse](https://vinish.dev/free-3d-models/horses)이며 [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)입니다. 게임에서는 재질과 갈기, 기승 동작을 추가했습니다. [표면 자료 출처](https://github.com/SKYRPG8957/BBAEBIUS/blob/main/Docs/CAST.md)와 [충격 데이터 출처](https://github.com/SKYRPG8957/BBAEBIUS/blob/main/Docs/IMPACT.md)를 유지하세요.
