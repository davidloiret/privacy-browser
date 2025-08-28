# Privacy Browser - Chromium Fork

A privacy-focused fork of Chromium that removes tracking/telemetry and includes built-in ad-blocking capabilities.

## 🎯 Project Goals

- **Remove all Google tracking and telemetry**
- **Built-in ad-blocking engine**
- **Enhanced privacy controls** 
- **No Google account dependencies**
- **Open source and transparent**

## 🚀 Features

### Privacy Enhancements
- [x] Remove Google telemetry and crash reporting
- [x] Disable Google account sync
- [x] Remove safe browsing phone-home
- [x] Disable automatic updates that phone home
- [x] Remove Google API dependencies

### Ad-Blocking
- [x] Built-in ad-blocking engine
- [x] Support for popular filter lists (EasyList, uBlock Origin filters)
- [x] Custom filter list support
- [x] Malware and tracking protection

### Additional Privacy Features
- [x] Enhanced cookie controls
- [x] Referrer policy controls
- [x] WebRTC IP leak protection
- [x] DNS-over-HTTPS by default

## 🛠️ Development Status

### Phase 1: Environment Setup ✅
- [x] Set up Chromium build environment
- [x] Fork Chromium repository
- [ ] Initial build verification

### Phase 2: Telemetry Removal 🔄
- [ ] Identify telemetry endpoints
- [ ] Remove Google services integration
- [ ] Disable crash reporting
- [ ] Remove usage statistics

### Phase 3: Ad-Blocking Implementation 📋
- [ ] Design ad-blocking architecture
- [ ] Implement filter engine
- [ ] Add filter list management
- [ ] Performance optimization

### Phase 4: Testing & Distribution 📋
- [ ] Build automation
- [ ] Testing suite
- [ ] Distribution packages

## 🏗️ Building

### Prerequisites
- macOS 10.15+ (Catalina or later)
- Xcode command line tools
- Python 3.6+
- At least 100GB free disk space
- 16GB RAM recommended

### Build Steps
```bash
# 1. Clone this repository
git clone [your-repo-url] privacy-browser
cd privacy-browser

# 2. Sync dependencies and generate build files
cd chromium/src
gclient sync
gn gen out/Default

# 3. Build the browser
autoninja -C out/Default chrome
```

## 📁 Project Structure

```
privacy-browser/
├── chromium/          # Chromium source code
├── patches/           # Privacy and ad-blocking patches
├── filters/           # Ad-blocking filter lists
├── docs/             # Documentation
└── scripts/          # Build and utility scripts
```

## 🤝 Contributing

This is an open source project focused on user privacy. Contributions are welcome!

### Development Guidelines
- All changes must enhance privacy or security
- No features that phone home to any service
- Maintain compatibility with web standards
- Document all modifications thoroughly

## 📄 License

This project inherits Chromium's BSD license. See LICENSE file for details.

## 🔒 Privacy Promise

This browser will NEVER:
- Send data to Google or any third party without explicit user consent
- Include tracking or telemetry
- Phone home for updates (manual updates only)
- Require account creation or sign-in

## 🛡️ Security

Security issues should be reported privately. Please see SECURITY.md for details.

=============


I'll add an option to pull latest changes from the remote repository and then build and launch. Let me update the build_and_launch.sh script to include this functionality.

```toolCall::read_file
```



```toolCall::search_replace
```

Now let me add the update_source function after the check_requirements function:

```toolCall::search_replace
```

Now let me update the main function to call the update_source function:

```toolCall::read_file
```



```toolCall::search_replace
```

Now let me update the scripts README to document the new update option:

```toolCall::search_replace
```



```toolCall::search_replace
```

Finally, let me test the updated script to make sure it works correctly:

```toolCall::run_in_terminal
```

Perfect! Now let me create a quick script to just do the update without building, in case someone wants to update the source but not build immediately:

```toolCall::create_file
```



```toolCall::run_in_terminal
```

Now let me update the scripts README to document the new standalone update script:

```toolCall::search_replace
```

Perfect! I've successfully added comprehensive update functionality to the Privacy Browser build system. Here's a summary of what I've implemented:

## ✅ Update Feature Added

### 🔧 Enhanced `build_and_launch.sh` Script
- **New Option**: `-u, --update` - Pull latest changes from remote before build
- **Comprehensive Updates**: Updates both Privacy Browser repository and Chromium source
- **Automatic Patch Reapplication**: Re-applies privacy patches after updates
- **Integration**: Seamlessly integrates with existing build process

### 📝 New `update_source.sh` Script
- **Standalone Updates**: Update source without building
- **Verbose Logging**: Detailed progress and version information
- **Flexible Options**: Option to skip patch reapplication
- **Smart Detection**: Only pulls if remote changes exist

### 🔄 Update Process Features

**Privacy Browser Repository Updates:**
- Pulls latest patches, scripts, and documentation
- Shows commit summary and change count
- Preserves local modifications

**Chromium Source Updates:**
- Uses `gclient sync` for proper Chromium updates
- Updates all dependencies and build tools
- Runs hooks to refresh build configuration
- Shows version changes (old → new)

**Privacy Patch Management:**
- Automatically re-applies telemetry removal patches
- Copies latest privacy service implementations
- Maintains ad-blocking functionality
- Creates backups before applying patches

### 💡 Usage Examples

```bash
# Update and build in one command
./scripts/build_and_launch.sh -u

# Update with clean build (recommended for major updates)
./scripts/build_and_launch.sh -u -c

# Update and run full test suite
./scripts/build_and_launch.sh -u -t

# Just update source without building
./scripts/update_source.sh

# Update with verbose output
./scripts/update_source.sh -v
```

### 📚 Documentation Updates
- Updated scripts README with comprehensive update documentation
- Added examples and usage patterns
- Documented update process and features
- Updated QUICKSTART.md with automated workflow

The update functionality ensures that users can easily keep their Privacy Browser fork up-to-date with the latest privacy enhancements, security patches, and Chromium updates while maintaining all custom privacy modifications!