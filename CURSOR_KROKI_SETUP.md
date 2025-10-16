# Cursor + Kroki Setup Guide

This guide will help you configure Cursor to render PlantUML diagrams using Kroki.

## Method 1: Markdown Preview Enhanced Extension (Recommended)

### Step 1: Install Extension
1. Open Cursor
2. Go to Extensions (Cmd+Shift+X)
3. Search for "Markdown Preview Enhanced"
4. Install the extension by Yiyi Wang

### Step 2: Configure Kroki Server
1. Open Cursor Settings (Cmd+,)
2. Search for "markdown-preview-enhanced.plantumlServer"
3. Set the value to: `https://kroki.io/plantuml/svg/`

### Step 3: Alternative Settings
You can also add these to your Cursor `settings.json`:

```json
{
  "markdown-preview-enhanced.plantumlServer": "https://kroki.io/plantuml/svg/",
  "markdown-preview-enhanced.enableTypographer": true,
  "markdown-preview-enhanced.enableEmojiSyntax": true,
  "markdown-preview-enhanced.enableExtendedTableSyntax": true,
  "markdown-preview-enhanced.enableCriticMarkupSyntax": true,
  "markdown-preview-enhanced.breakOnSingleNewLine": false,
  "markdown-preview-enhanced.breakOnDoubleNewLine": true
}
```

## Method 2: Kroki Extension (Alternative)

### Step 1: Install Kroki Extension
1. Open Cursor
2. Go to Extensions (Cmd+Shift+X)
3. Search for "Kroki"
4. Install the official Kroki extension

### Step 2: Configure Kroki Extension
1. Open Cursor Settings (Cmd+,)
2. Search for "kroki"
3. Set the server URL to: `https://kroki.io`

## Method 3: Manual Configuration

### Step 1: Open Cursor Settings
- Press `Cmd+,` (macOS) or `Ctrl+,` (Windows/Linux)
- Or go to Cursor → Preferences → Settings

### Step 2: Edit settings.json
1. Click the "Open Settings (JSON)" icon in the top-right corner
2. Add the following configuration:

```json
{
  "markdown-preview-enhanced.plantumlServer": "https://kroki.io/plantuml/svg/",
  "markdown-preview-enhanced.enableTypographer": true,
  "markdown-preview-enhanced.enableEmojiSyntax": true,
  "markdown-preview-enhanced.enableExtendedTableSyntax": true,
  "markdown-preview-enhanced.enableCriticMarkupSyntax": true,
  "markdown-preview-enhanced.breakOnSingleNewLine": false,
  "markdown-preview-enhanced.breakOnDoubleNewLine": true,
  "markdown-preview-enhanced.enableHTML5Embed": true,
  "markdown-preview-enhanced.enableHTML5EmbedAudio": true,
  "markdown-preview-enhanced.enableHTML5EmbedVideo": true
}
```

## Testing the Setup

### Step 1: Open Test File
Open `test-kroki.md` in Cursor

### Step 2: Preview Markdown
- Press `Cmd+Shift+V` to open markdown preview
- Or right-click and select "Markdown Preview Enhanced: Open Preview to the Side"

### Step 3: Verify Diagrams
You should see:
- Sequence diagrams
- State diagrams
- Class diagrams
- Activity diagrams

All rendered as images, not code blocks.

## Troubleshooting

### Issue: Diagrams not rendering
**Solution:**
1. Check internet connection
2. Verify extension is installed
3. Check settings.json configuration
4. Try restarting Cursor

### Issue: "PlantUML server not configured"
**Solution:**
1. Ensure `markdown-preview-enhanced.plantumlServer` is set
2. Value should be: `https://kroki.io/plantuml/svg/`
3. Restart Cursor after changing settings

### Issue: Slow rendering
**Solution:**
1. Try alternative Kroki server: `https://kroki.io/plantuml/png/`
2. Check your internet connection
3. Consider using local PlantUML (see PLANTUML_SETUP.md)

### Issue: Extension not found
**Solution:**
1. Make sure you're in the Extensions view (Cmd+Shift+X)
2. Search for "Markdown Preview Enhanced"
3. Look for the one by Yiyi Wang
4. If not found, try installing from VS Code marketplace

## Alternative: Local PlantUML Setup

If you prefer local rendering:

### Step 1: Use Local PlantUML
Set `markdown-preview-enhanced.plantumlJarPath` to:
`/Users/danielmcshan/GitHub/AirPurifier/plantuml-official.jar`

### Step 2: Verify Java Installation
```bash
java -version
```

### Step 3: Test Local PlantUML
```bash
cd /Users/danielmcshan/GitHub/AirPurifier
java -jar plantuml-official.jar -version
```

## Cursor-Specific Features

### Keyboard Shortcuts
- `Cmd+Shift+V`: Open markdown preview
- `Cmd+K V`: Open preview to the side
- `Cmd+Shift+P`: Command palette

### Preview Modes
- **Live Preview**: Updates as you type
- **Side Preview**: Shows preview alongside editor
- **Full Screen**: Full-screen preview mode

### Export Options
- Export to HTML
- Export to PDF
- Export to PNG
- Export to SVG

## Project Files Ready

Your project now has:
- ✅ `UI.md` - AirPurifier design with PlantUML diagrams
- ✅ `test-kroki.md` - Test document with sample diagrams
- ✅ `KROKI_SETUP.md` - General Kroki setup guide
- ✅ `CURSOR_KROKI_SETUP.md` - This Cursor-specific guide
- ✅ `plantuml-official.jar` - Local PlantUML (backup option)

## Quick Start Commands

```bash
# Open Cursor in current directory
cursor .

# Open specific file
cursor UI.md

# Open test file
cursor test-kroki.md
```

## Verification Checklist

- [ ] Markdown Preview Enhanced extension installed
- [ ] Kroki server URL configured
- [ ] Test file opens and shows rendered diagrams
- [ ] UI.md shows AirPurifier diagrams
- [ ] Preview updates when editing diagrams

## Support

If you encounter issues:
1. Check the Cursor documentation
2. Verify extension settings
3. Test with the provided sample files
4. Try alternative rendering methods

Your AirPurifier UI diagrams should now render beautifully in Cursor!