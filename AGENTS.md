# Priston development

- Read README.md and Docs/DEVELOPMENT.md. The first playable is a single-player slice. Follow Docs/ROADMAP.md for later work.
- Use Unreal 5.9 and the executable Scripts/mac.sh helper. Keep runtime code portable across Mac and Windows. Keep tools and editor-only APIs out of game builds.
- Use original artwork and story. Describe the provenance of any new asset. Check Git LFS pointers before commits.
- Only one editor or coding assistant should change a map or Blueprint at a time. Save and checkpoint before large asset changes. Preserve unrelated work.
- After changing gameplay, build and run the packaged tour. Check the actual viewport size and inspect captures when changing art or UI.
- Keep generated outputs, local configuration, credentials and engine files out of the repository.
