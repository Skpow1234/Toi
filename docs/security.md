# Toi - Security notes

## Security notes

- Bound all text field buffers.
- Wipe secrets on free if password fields exist.
- Do not log field values by default.
- Submit handlers in apps must still treat values as untrusted.
