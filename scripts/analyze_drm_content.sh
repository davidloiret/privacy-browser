#!/bin/bash

# DRM Content Analysis Tool
# Analyzes captured DRM content for debugging purposes

set -e

DRM_DEBUG_DIR="/tmp/drm_debug"
ANALYSIS_DIR="/tmp/drm_analysis"

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

echo -e "${BLUE}DRM Content Analysis Tool${NC}"
echo "=================================="

# Check if debug directory exists
if [ ! -d "$DRM_DEBUG_DIR" ]; then
    echo -e "${RED}Error: DRM debug directory not found: $DRM_DEBUG_DIR${NC}"
    exit 1
fi

# Create analysis directory
mkdir -p "$ANALYSIS_DIR"

# Function to analyze video content
analyze_video() {
    local file="$1"
    local filename=$(basename "$file")
    
    echo -e "${YELLOW}Analyzing video: $filename${NC}"
    
    if command -v ffprobe > /dev/null 2>&1; then
        echo "Video information:"
        ffprobe -v quiet -print_format json -show_format -show_streams "$file" > "$ANALYSIS_DIR/${filename}.json" 2>/dev/null || {
            echo "Could not analyze with ffprobe, trying file command..."
            file "$file" > "$ANALYSIS_DIR/${filename}.info"
        }
    else
        echo "ffprobe not available, using file command..."
        file "$file" > "$ANALYSIS_DIR/${filename}.info"
    fi
    
    # Get file size and check for video patterns
    local size=$(stat -f%z "$file" 2>/dev/null || stat -c%s "$file" 2>/dev/null)
    echo "File size: $size bytes"
    
    # Check for common video patterns
    local h264_pattern=$(hexdump -C "$file" | head -20 | grep -c "00 00 00 01" || echo 0)
    if [ "$h264_pattern" -gt 0 ]; then
        echo "Detected H.264 NAL units"
    fi
    
    echo ""
}

# Function to analyze audio content
analyze_audio() {
    local file="$1"
    local filename=$(basename "$file")
    
    echo -e "${YELLOW}Analyzing audio: $filename${NC}"
    
    if command -v ffprobe > /dev/null 2>&1; then
        ffprobe -v quiet -print_format json -show_format -show_streams "$file" > "$ANALYSIS_DIR/${filename}.json" 2>/dev/null || {
            file "$file" > "$ANALYSIS_DIR/${filename}.info"
        }
    else
        file "$file" > "$ANALYSIS_DIR/${filename}.info"
    fi
    
    echo ""
}

# Function to extract metadata
extract_metadata() {
    local meta_file="$1"
    local filename=$(basename "$meta_file" .meta)
    
    echo -e "${GREEN}Metadata for: $filename${NC}"
    
    if [ -f "$meta_file" ]; then
        cat "$meta_file"
        echo ""
        
        # Parse metadata for analysis
        local source_url=$(grep "Source URL:" "$meta_file" | cut -d' ' -f3-)
        local session_id=$(grep "Session ID:" "$meta_file" | cut -d' ' -f3)
        local content_type=$(grep "Content Type:" "$meta_file" | cut -d' ' -f3)
        local size=$(grep "Size:" "$meta_file" | cut -d' ' -f2)
        
        echo "Parsed metadata:"
        echo "  URL: $source_url"
        echo "  Session: $session_id"
        echo "  Type: $content_type"
        echo "  Size: $size"
        echo ""
    fi
}

# Function to generate summary report
generate_summary() {
    echo -e "${BLUE}Generating summary report...${NC}"
    
    local report_file="$ANALYSIS_DIR/drm_analysis_report.txt"
    
    cat > "$report_file" << EOF
DRM Content Analysis Report
Generated: $(date)
Analysis Directory: $ANALYSIS_DIR
Source Directory: $DRM_DEBUG_DIR

=== File Summary ===
EOF

    local total_files=0
    local video_files=0
    local audio_files=0
    local meta_files=0
    local total_size=0
    
    for file in "$DRM_DEBUG_DIR"/*; do
        if [ -f "$file" ]; then
            total_files=$((total_files + 1))
            local size=$(stat -f%z "$file" 2>/dev/null || stat -c%s "$file" 2>/dev/null)
            total_size=$((total_size + size))
            
            case "$file" in
                *.h264|*.mp4|*.avi) video_files=$((video_files + 1)) ;;
                *.aac|*.mp3|*.wav) audio_files=$((audio_files + 1)) ;;
                *.meta) meta_files=$((meta_files + 1)) ;;
            esac
        fi
    done
    
    cat >> "$report_file" << EOF
Total files: $total_files
Video files: $video_files  
Audio files: $audio_files
Metadata files: $meta_files
Total size: $total_size bytes ($(($total_size / 1024 / 1024)) MB)

=== Detailed Analysis ===
EOF

    # Analyze each file
    for file in "$DRM_DEBUG_DIR"/*; do
        if [ -f "$file" ] && [[ ! "$file" == *.meta ]]; then
            echo "File: $(basename "$file")" >> "$report_file"
            echo "Size: $(stat -f%z "$file" 2>/dev/null || stat -c%s "$file" 2>/dev/null) bytes" >> "$report_file"
            echo "Modified: $(stat -f%Sm "$file" 2>/dev/null || stat -c%y "$file" 2>/dev/null)" >> "$report_file"
            
            # Check for corresponding metadata
            if [ -f "${file}.meta" ]; then
                echo "Metadata available: Yes" >> "$report_file"
                grep "Source URL\|Content Type" "${file}.meta" >> "$report_file" || true
            else
                echo "Metadata available: No" >> "$report_file"
            fi
            echo "" >> "$report_file"
        fi
    done
    
    echo -e "${GREEN}Summary report saved to: $report_file${NC}"
}

# Main analysis routine
echo "Starting DRM content analysis..."
echo "Source directory: $DRM_DEBUG_DIR"
echo "Analysis directory: $ANALYSIS_DIR"
echo ""

# Check if there are any files to analyze
if [ -z "$(ls -A "$DRM_DEBUG_DIR" 2>/dev/null)" ]; then
    echo -e "${YELLOW}No files found in DRM debug directory.${NC}"
    echo "Make sure DRM debugging is enabled and content has been captured."
    exit 0
fi

# Analyze all content files
for file in "$DRM_DEBUG_DIR"/*; do
    if [ -f "$file" ]; then
        case "$file" in
            *.meta)
                extract_metadata "$file"
                ;;
            *.h264|*.mp4|*.avi)
                analyze_video "$file"
                ;;
            *.aac|*.mp3|*.wav)
                analyze_audio "$file"
                ;;
            *.bin)
                echo -e "${YELLOW}Binary file: $(basename "$file")${NC}"
                local size=$(stat -f%z "$file" 2>/dev/null || stat -c%s "$file" 2>/dev/null)
                echo "Size: $size bytes"
                hexdump -C "$file" | head -5
                echo ""
                ;;
        esac
    fi
done

# Generate summary report
generate_summary

echo -e "${GREEN}Analysis complete!${NC}"
echo "Analysis results saved to: $ANALYSIS_DIR"
echo ""
echo "Available commands:"
echo "  View report: cat $ANALYSIS_DIR/drm_analysis_report.txt"
echo "  Browse files: ls -la $ANALYSIS_DIR"
echo "  Clean analysis: rm -rf $ANALYSIS_DIR"