# Configuração do Firebase Test Lab no GitHub Actions

Este documento explica como configurar os segredos necessários para o job `firebase-testlab` rodar no CI.

## 1. Criar projeto no Google Cloud

```bash
# Se já tem o gcloud instalado e autenticado:
gcloud projects create sotc-android-testlab --name="SotC-Android Test Lab"
gcloud config set project sotc-android-testlab
```

Ou crie pelo console: https://console.cloud.google.com/projectcreate

## 2. Habilitar as APIs necessárias

```bash
gcloud services enable \
  firebase.googleapis.com \
  testing.googleapis.com \
  toolresults.googleapis.com \
  cloudbuild.googleapis.com \
  storage.googleapis.com
```

## 3. Criar bucket GCS para resultados

```bash
# Bucket precisa ser único globalmente
gsutil mb -l us-central1 gs://sotc-android-testlab-results
# Ou use o console: https://console.cloud.google.com/storage/browser
```

## 4. Criar Service Account com permissões

```bash
gcloud iam service-accounts create sotc-testlab-runner \
  --display-name="SotC Test Lab Runner"

# Permissões mínimas:
gcloud projects add-iam-policy-binding sotc-android-testlab \
  --member="serviceAccount:sotc-testlab-runner@sotc-android-testlab.iam.gserviceaccount.com" \
  --role="roles/firebase.testlab.admin"

gcloud projects add-iam-policy-binding sotc-android-testlab \
  --member="serviceAccount:sotc-testlab-runner@sotc-android-testlab.iam.gserviceaccount.com" \
  --role="roles/storage.objectAdmin"

# Para o bucket de resultados especificamente:
gsutil iam ch serviceAccount:sotc-testlab-runner@sotc-android-testlab.iam.gserviceaccount.com:objectAdmin \
  gs://sotc-android-testlab-results
```

## 5. Gerar a chave JSON da Service Account

```bash
gcloud iam service-accounts keys create ~/sotc-testlab-key.json \
  --iam-account=sotc-testlab-runner@sotc-android-testlab.iam.gserviceaccount.com
```

## 6. Adicionar os segredos no GitHub

Vá em **Settings → Secrets and variables → Actions → Repository secrets** e adicione:

| Nome do segredo | Valor |
|---|---|
| `GCP_SA_KEY` | **Conteúdo completo do arquivo `sotc-testlab-key.json`** (copie e cole tudo) |
| `GCP_PROJECT_ID` | `sotc-android-testlab` (ou o ID do seu projeto) |
| `GCP_RESULTS_BUCKET` | `sotc-android-testlab-results` (nome do bucket sem `gs://`) |

## 7. Testar localmente (opcional)

```bash
# Autentique com a service account
gcloud auth activate-service-account --key-file=~/sotc-testlab-key.json
gcloud config set project sotc-android-testlab

# Build o APK e o test APK localmente
./gradlew assembleDebug assembleAndroidTest

# Rode no Test Lab manualmente
gcloud firebase test android run \
  --type=instrumentation \
  --app=app/build/outputs/apk/debug/app-debug.apk \
  --test=app/build/outputs/apk/androidTest/debug/app-debug-androidTest.apk \
  --device model=cheetah,version=35,locale=en,orientation=portrait \
  --device model=cm3q,version=35,locale=en,orientation=portrait \
  --timeout=10m \
  --results-bucket=gs://sotc-android-testlab-results \
  --results-dir=manual-test \
  --no-record-video \
  --no-performance-metrics \
  --test-targets=io.github.ajncsystem.sotc.LauncherSmokeTest
```

## 8. Ver resultados

Após o workflow rodar, os resultados aparecem em:
- **GitHub Actions:** aba "Firebase Test Lab" no job (link direto pro console do Firebase)
- **Console do Firebase:** https://console.firebase.google.com/project/sotc-android-testlab/testlab
- **Bucket GCS:** `gs://sotc-android-testlab-results/firebase-testlab/<run_id>/` (logs, screenshots, vídeos se habilitado)

## Dispositivos usados no workflow

| Modelo | Codename | Adreno | Android | Por quê |
|---|---|---|---|---|
| Pixel 9 | `cheetah` | 750 | 15 (API 35) | Referência Google, Adreno 750 (8 Gen 3) |
| Galaxy S24 | `cm3q` | 750 | 15 (API 35) | Samsung, mesmo Adreno 750, One UI diferente |

Se quiser testar outros dispositivos, veja a lista:
```bash
gcloud firebase test android models list --filter="version=35"
```

## Troubleshooting

| Erro | Causa provável |
|---|---|
| `PERMISSION_DENIED` no `gcloud firebase test` | Service account sem `roles/firebase.testlab.admin` ou bucket sem `storage.objectAdmin` |
| `No test APK found` | `assembleAndroidTest` não rodou; o workflow tenta construir mas pode falhar se o `gradle` não tiver cache |
| `Device not available` | O modelo/versão não está disponível no momento; tente outro da lista |
| `UnsatisfiedLinkError` no teste | O driver Turnip empacotado não é compatível com o Adreno do dispositivo (exatamente o que queremos detectar!) |

## Custos

- **Spark (grátis):** 5 testes/dia, 1 dispositivo por teste, 15 min/teste
- **Blaze (pay-as-you-go):** ~$1/hora/dispositivo virtual, ~$5/hora/dispositivo físico
- O workflow usa 2 dispositivos × ~5 min = ~10 device-minutos por push → **grátis no Spark** para uso diário normal