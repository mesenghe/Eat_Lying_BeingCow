# Release Checklist

## 목적

이 문서는 패키징 전 정리부터 배포판 제작, 출시 후 프로젝트 정리까지의 절차입니다.
각 단계는 별도 task로 만들고, task 문서의 `확인 모드`는 `에이전트 참고 확인 허용`을 권장합니다.

## 1. 패키징 전 정리 (task 1개)

- [ ] 배포에 포함할 맵을 `Config/DefaultGame.ini`의 `+MapsToCook`에 정리 (`Tools/package_windows.ps1`이 이 목록을 그대로 사용)
- [ ] 배포 맵 기준으로 쓰지 않는 Content 조사. 삭제하지 않고 프로젝트 밖 보관 폴더로 옮기는 안을 사용자에게 제안
- [ ] 에셋 참조 누락·ObjectRedirector 조사와 정리
- [ ] 성능 점검 항목(CPU·UI·그래픽·메모리·로딩·네트워크·오디오) 중 사용자가 고른 항목만 진행
- [ ] Development 패키지를 만들어 실행 확인

## 2. 배포판 정리 (task 1개)

- [ ] 디버그 단축키·디버그 출력·테스트용 치트 끄기 (기본값을 끄고 개발 중에만 켜는 방식)
- [ ] `PrintString`·화면 디버그 메시지로 보여 주던 플레이어 안내를 Shipping에서도 보이는 HUD 안내로 전환 (Shipping은 화면 디버그 메시지를 표시하지 않음)
- [ ] 배포 안내문 `Tools/Release/README_KR.txt`를 프로젝트에 맞게 작성 (실행 방법, 필수 구성 요소, 저장 위치, 멀티플레이 접속 방법)
- [ ] 프로젝트 이름·회사 이름·아이콘 등 프로젝트 설정 확인

## 3. 패키징과 배포 압축 (task 1개)

- [ ] 에디터를 모두 종료 (`docs/AGENT_COORDINATION.md`의 `빌드·에디터·에셋`)
- [ ] `Tools/package_windows.ps1 -DryRun`으로 명령 확인
- [ ] `Tools/package_windows.ps1 -Configuration Development`로 패키지 → 실행 확인
- [ ] `Tools/package_windows.ps1 -Configuration Shipping -Zip`으로 최종 패키지와 zip 생성
- [ ] zip을 새 폴더에 풀어 실행 확인 (압축 경로 문제 확인)
- [ ] 멀티플레이 프로젝트는 다른 PC에서 직접 IP 접속 확인 (`docs/NETWORK_CHECKLIST.md`의 `패키지 실행`)
- [ ] 최종 배포본 경로와 코드 기준(커밋 또는 날짜)을 로그에 기록

## 4. 출시 후 정리 (task 1개)

- [ ] 최종 배포본 외의 이전 패키지 삭제 여부를 사용자에게 확인
- [ ] `Intermediate/`, `Saved/` 캐시, `DerivedDataCache/` 등 다시 생성 가능한 폴더 정리 (삭제 전 대상 목록과 용량을 보고)
- [ ] 1단계에서 보관한 미사용 Content의 최종 처리 결정
- [ ] 정리 후 Editor 정식 빌드와 Development 패키지로 프로젝트가 그대로 동작하는지 확인
- [ ] `docs/HARNESS.md`의 `프로젝트 종료 회고` 진행

## 주의 (이전 프로젝트 실패 사례)

- .NET Framework의 `ZipFile.CreateFromDirectory`는 zip 안 경로를 `\`로 기록해 일부 압축 프로그램에서 폴더가 풀리지 않습니다. 배포 압축은 `Tools/Release/make_release_zip.ps1`을 사용합니다.
- Mac 실행 파일은 macOS와 Xcode가 있어야 만들 수 있습니다. 크로스플레이는 기획 단계에서 범위를 정합니다.
- 패키징은 에디터 실행 중에 하지 않습니다.
