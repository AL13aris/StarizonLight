# Project Instructions

## Project

This is an Unreal Engine 5 project primarily developed in C++.

## General Rules

- Read and understand existing code before modifying it.
- Preserve the current architecture unless there is a clear reason to change it.
- Prefer small, focused changes.
- Do not modify unrelated files.
- Follow existing naming and coding conventions.

## Unreal Engine

- Follow Unreal Engine C++ conventions.
- Do not manually modify generated files.
- Avoid unnecessary Tick usage.
- Prefer event-driven behavior where appropriate.
- Respect UObject lifetime and Unreal GC rules.
- Preserve Blueprint compatibility unless explicitly asked otherwise.

## Generated / Temporary Directories

Do not manually modify files inside:

- Binaries/
- Intermediate/
- DerivedDataCache/
- Saved/
- .vs/

## Git

- Do not commit unless explicitly requested.
- Do not push unless explicitly requested.
- Do not rewrite Git history.
- Do not delete branches.
- Review the diff after making changes.

## Workflow

For significant changes:

1. Inspect relevant files.
2. Understand the existing execution flow.
3. Identify dependencies and possible side effects.
4. Propose the intended change.
5. Make the minimum necessary modifications.
6. Review the diff.
7. Build or test when practical.
8. Report what changed, what was verified, and what remains unresolved.

## Communication

- Respond primarily in Korean.
- Keep C++, Unreal Engine, API, class, function, and identifier names in English.