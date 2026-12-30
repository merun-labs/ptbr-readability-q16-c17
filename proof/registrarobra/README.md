# Cryptographic Prior-Art Proofs — `ZND-25` (`ptbr-readability-q16-c17` · `v1.0.0`)

This directory archives definitive, independently verifiable prior-art certificates and OpenTimestamps (`.ots`) proofs anchored on the **Bitcoin Mainnet** via [RegistrarObra](https://registrarobra.com.br/verificar) (zero-upload local SHA-256 hashing; no private cadastral form is published here).

## Bitcoin Mainnet Anchor (Confirmed)

- **Bitcoin Block:** `#982298`
- **Block Hash:** `000000000000000000022df1d557ce00facacb2fe01afdfadacd0afff6e90100`
- **Block Timestamp:** `2026-12-30 11:33:57 UTC` (`30/12/2026 08:33:57 BRT`)
- **Bitcoin Transaction:** [`86451d580b653651f32e107a09c2c4e582c5c27047c7fba2513d1b61bbdc996a`](https://mempool.space/tx/86451d580b653651f32e107a09c2c4e582c5c27047c7fba2513d1b61bbdc996a)
- **Merkle Batch ID:** `fd9222f9-3a8d-418f-abfb-85c0a6b4e61a`
- **Declared Author / Entity:** `R. Morbeck` — `Merun Labs Ltda` (`ORCID 0009-0009-8291-4263`)

## Anchored Artifacts (`v1.0.0`)

| Artifact | Reference | Registration ID | SHA-256 (Original File) | Certificates | OTS Proof |
| :--- | :---: | :--- | :--- | :---: | :--- |
| `paper/ZND-25_Deterministic_PTBR_Readability_Law15263_Q16_C17_EN.pdf` | `REG-2026-1230-9555042C` | `9555042c-c2bd-4c3b-8478-805558c18686` | `b0ff3fc2de0766277147766aac79f24703198f1a807f4d48951b79de080d9627` | `paper-en/` (`8` langs) | `ots/prova-blockchain-arquivo-9555042C.ots` |
| `paper/ZND-25_Metricas_Legibilidade_Lei_15263_Q16_C17_PT-BR.pdf` | `REG-2026-1230-23A3DA8D` | `23a3da8d-361a-4803-9c53-d422a23324bf` | `b872c550924728199e8e32993a44bf9a4c6377d9e73bd6ab81c5b65a1f21af4c` | `paper-pt-br/` (`8` langs) | `ots/prova-blockchain-arquivo-23A3DA8D.ots` |
| `ptbr-readability-q16-c17_v1.0.0_2026-12-29_SOURCE_SNAPSHOT.txt` (canonical deterministic `v1.0.0` source manifest) | `REG-2026-1230-526F9F6B` | `526f9f6b-0a6b-4a9d-9b37-a439532c3471` | `055ea91058d0d8afe6224bf716b49d2af90acde157cea6364dae8cff51c76fcb` | `source-v1.0.0/` (`en`) | `ots/prova-blockchain-arquivo-526F9F6B.ots` |

## Independent Verification (Zero Dependence on RegistrarObra)

Because future releases on `main` may revise the PDFs while these `.ots` proofs are permanently bound to the exact `v1.0.0` bytes, always extract the tagged `v1.0.0` PDF via `git show` before verifying with `ots`:

```bash
# Verify EN preprint (v1.0.0) against Bitcoin block #982298
git show v1.0.0:paper/ZND-25_Deterministic_PTBR_Readability_Law15263_Q16_C17_EN.pdf > /tmp/ZND-25_EN_v1.0.0.pdf
sha256sum /tmp/ZND-25_EN_v1.0.0.pdf
# Expected: b0ff3fc2de0766277147766aac79f24703198f1a807f4d48951b79de080d9627
ots verify -f /tmp/ZND-25_EN_v1.0.0.pdf proof/registrarobra/ots/prova-blockchain-arquivo-9555042C.ots

# Verify PT-BR preprint (v1.0.0) against Bitcoin block #982298
git show v1.0.0:paper/ZND-25_Metricas_Legibilidade_Lei_15263_Q16_C17_PT-BR.pdf > /tmp/ZND-25_PT-BR_v1.0.0.pdf
sha256sum /tmp/ZND-25_PT-BR_v1.0.0.pdf
# Expected: b872c550924728199e8e32993a44bf9a4c6377d9e73bd6ab81c5b65a1f21af4c
ots verify -f /tmp/ZND-25_PT-BR_v1.0.0.pdf proof/registrarobra/ots/prova-blockchain-arquivo-23A3DA8D.ots
```

Alternatively, verify any SHA-256 directly on any public Bitcoin explorer (`mempool.space` / `blockstream.info`) or at `https://registrarobra.com.br/verificar`.
