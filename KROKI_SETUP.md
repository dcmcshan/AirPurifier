# Kroki Setup Guide for PlantUML

## What is Kroki?

Kroki is an online diagram-as-a-service that supports multiple diagram types including PlantUML. It's a great alternative to running PlantUML locally and works well with markdown preview extensions.

## Setup Options

### Option 1: Use Public Kroki Server (Recommended)

The public Kroki server at `https://kroki.io` is free and reliable for most use cases.

#### For VSCode with Markdown Preview Enhanced:

1. Install "Markdown Preview Enhanced" extension
2. Open VSCode Settings (Cmd+,)
3. Search for "markdown-preview-enhanced.plantumlServer"
4. Set the value to: `https://kroki.io/plantuml/svg/`

#### For coc.nvim:

Add to your `coc-settings.json`:
```json
{
  "markdown-preview-enhanced.plantumlServer": "https://kroki.io/plantuml/svg/"
}
```

### Option 2: Self-Hosted Kroki (Advanced)

If you need more control or want to run Kroki locally:

#### Using Docker:
```bash
docker run -d --name kroki -p 8000:8000 yuzutech/kroki
```

Then use: `http://localhost:8000/plantuml/svg/`

#### Using Docker Compose:
```yaml
version: '3'
services:
  kroki:
    image: yuzutech/kroki
    ports:
      - "8000:8000"
    environment:
      - KROKI_SAFE_MODE=secure
```

## Testing Kroki Setup

### Test 1: Basic PlantUML Diagram

Create a test file `test-diagram.md`:

````markdown
# Test PlantUML with Kroki

```plantuml
@startuml
Alice -> Bob: Hello
Bob -> Alice: Hi there!
@enduml
```
````

### Test 2: AirPurifier UI Diagram

The diagrams in `UI.md` should render automatically with Kroki.

## Supported Diagram Types

Kroki supports many diagram types beyond PlantUML:

- **PlantUML**: Class, sequence, use case, activity, etc.
- **Mermaid**: Flowcharts, sequence diagrams, Gantt charts
- **Ditaa**: ASCII art to diagrams
- **BlockDiag**: Block diagrams
- **BPMN**: Business Process Model
- **Excalidraw**: Hand-drawn style diagrams
- And many more...

## VSCode Configuration

### Complete VSCode Settings

Add these to your VSCode `settings.json`:

```json
{
  "markdown-preview-enhanced.plantumlServer": "https://kroki.io/plantuml/svg/",
  "markdown-preview-enhanced.enableTypographer": true,
  "markdown-preview-enhanced.enableEmojiSyntax": true,
  "markdown-preview-enhanced.enableExtendedTableSyntax": true,
  "markdown-preview-enhanced.enableCriticMarkupSyntax": true
}
```

### Alternative: Use Kroki Extension

Install the "Kroki" extension by Kroki for direct diagram editing:

1. Go to Extensions (Cmd+Shift+X)
2. Search for "Kroki"
3. Install the official Kroki extension

## Troubleshooting

### Common Issues:

1. **Diagrams not rendering**: Check your internet connection
2. **Slow rendering**: Try a different Kroki server
3. **Syntax errors**: Validate PlantUML syntax

### Alternative Kroki Servers:

- `https://kroki.io/plantuml/svg/` (Primary)
- `https://kroki.io/plantuml/png/` (PNG output)
- `https://kroki.io/plantuml/svg/` (SVG output)

### Test Connection:

```bash
curl -X POST https://kroki.io/plantuml/svg/ \
  -H "Content-Type: text/plain" \
  -d "@startuml
Alice -> Bob: Hello
@enduml"
```

## Current Project Integration

Your `UI.md` file contains PlantUML diagrams that will work with Kroki:

1. **Startup Screen Diagram**: Shows device startup flow
2. **Runtime Screen Diagram**: Shows main operational display
3. **User Interaction Flow**: State machine diagram

## Benefits of Using Kroki

✅ **No local Java installation required**
✅ **Always up-to-date PlantUML version**
✅ **Fast rendering**
✅ **Multiple output formats (SVG, PNG)**
✅ **Supports many diagram types**
✅ **Free and reliable**

## Next Steps

1. Configure your editor with Kroki server URL
2. Test with the provided examples
3. View your `UI.md` file with rendered diagrams
4. Enjoy seamless diagram rendering!

## Quick Start Commands

```bash
# Test Kroki connection
curl -X POST https://kroki.io/plantuml/svg/ -H "Content-Type: text/plain" -d "@startuml\nAlice -> Bob: Hello\n@enduml"

# View current directory
ls -la *.md

# Open UI.md in VSCode to see rendered diagrams
code UI.md
```