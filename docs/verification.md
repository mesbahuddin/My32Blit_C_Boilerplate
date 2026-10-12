# Boilerplate baseline verification

Run the coordinated [Phase 0 verification workflow](../../My32Blit_C_Tools/docs/verification.md):

```powershell
& ../My32Blit_C_Tools/.venv/Scripts/python.exe -B ../My32Blit_C_Tools/verify_workspace.py
```

It builds this template in a new directory, validates its emitted package against its `.bin`, and checks actual ELF relocation behavior. Generated sprite and memory-layout reports preserve audit evidence. Existing known defects remain visible as expected failures; this phase introduces regression infrastructure without correcting those defects.
