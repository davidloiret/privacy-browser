#!/bin/bash

# DRM Content Converter
# Converts captured DRM content to standard playable formats

set -e

DRM_DEBUG_DIR="/tmp/drm_debug"
OUTPUT_DIR="/tmp/drm_converted"

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

echo -e "${BLUE}DRM Content Converter${NC}"
echo "======================"

# Check dependencies
check_dependencies() {
    local missing_deps=()
    
    if ! command -v ffmpeg > /dev/null 2>&1; then
        missing_deps+=("ffmpeg")
    fi
    
    if [ ${#missing_deps[@]} -gt 0 ]; then
        echo -e "${RED}Missing dependencies: ${missing_deps[*]}${NC}"
        echo "Please install the required tools:"
        echo "  macOS: brew install ffmpeg"
        echo "  Linux: sudo apt-get install ffmpeg"
        exit 1
    fi
}

# Function to convert H.264 content
convert_h264() {
    local input_file="$1"
    local filename=$(basename "$input_file" .h264)
    local output_file="$OUTPUT_DIR/${filename}.mp4"
    
    echo -e "${YELLOW}Converting H.264: $filename${NC}"
    
    # Try to convert with different approaches
    if ffmpeg -f h264 -i "$input_file" -c copy "$output_file" -y 2>/dev/null; then
        echo -e "${GREEN}✓ Successfully converted to MP4${NC}"
    elif ffmpeg -f h264 -i "$input_file" -c:v libx264 -preset fast "$output_file" -y 2>/dev/null; then
        echo -e "${GREEN}✓ Successfully re-encoded to MP4${NC}"
    else
        echo -e "${RED}✗ Failed to convert H.264 content${NC}"
        # Try to at least copy as raw
        cp "$input_file" "$OUTPUT_DIR/${filename}.h264"
        echo "Raw file copied for manual analysis"
    fi
    
    echo ""
}

# Function to convert AAC content  
convert_aac() {
    local input_file="$1"
    local filename=$(basename "$input_file" .aac)
    local output_file="$OUTPUT_DIR/${filename}.m4a"
    
    echo -e "${YELLOW}Converting AAC: $filename${NC}"
    
    if ffmpeg -f aac -i "$input_file" -c copy "$output_file" -y 2>/dev/null; then
        echo -e "${GREEN}✓ Successfully converted to M4A${NC}"
    elif ffmpeg -f aac -i "$input_file" -c:a aac "$output_file" -y 2>/dev/null; then
        echo -e "${GREEN}✓ Successfully re-encoded to M4A${NC}"
    else
        echo -e "${RED}✗ Failed to convert AAC content${NC}"
        cp "$input_file" "$OUTPUT_DIR/${filename}.aac"
        echo "Raw file copied for manual analysis"
    fi
    
    echo ""
}

# Function to analyze and convert binary files
convert_binary() {
    local input_file="$1"
    local filename=$(basename "$input_file" .bin)
    
    echo -e "${YELLOW}Analyzing binary: $filename${NC}"
    
    # Try to detect content type from binary patterns
    local header=$(hexdump -C "$input_file" | head -1)
    
    if echo "$header" | grep -q "00 00 00 01"; then
        echo "Detected H.264 pattern, attempting conversion..."
        local output_file="$OUTPUT_DIR/${filename}_detected.mp4"
        
        if ffmpeg -f h264 -i "$input_file" -c:v libx264 -preset fast "$output_file" -y 2>/dev/null; then
            echo -e "${GREEN}✓ Successfully converted binary to MP4${NC}"
        else
            echo -e "${RED}✗ Failed to convert binary as H.264${NC}"
        fi
    elif echo "$header" | grep -q "ff f[0-9a-f]"; then
        echo "Detected AAC pattern, attempting conversion..."
        local output_file="$OUTPUT_DIR/${filename}_detected.m4a"
        
        if ffmpeg -f aac -i "$input_file" -c:a aac "$output_file" -y 2>/dev/null; then
            echo -e "${GREEN}✓ Successfully converted binary to M4A${NC}"
        else
            echo -e "${RED}✗ Failed to convert binary as AAC${NC}"
        fi
    else
        echo "Unknown binary format, copying for manual analysis"
        cp "$input_file" "$OUTPUT_DIR/${filename}.bin"
    fi
    
    echo ""
}

# Function to create a playlist from converted content
create_playlist() {
    local playlist_file="$OUTPUT_DIR/converted_content.m3u"
    
    echo -e "${BLUE}Creating playlist...${NC}"
    
    cat > "$playlist_file" << EOF
#EXTM3U
#EXT-X-VERSION:3
# DRM Converted Content Playlist
# Generated: $(date)

EOF

    for file in "$OUTPUT_DIR"/*.mp4 "$OUTPUT_DIR"/*.m4a; do
        if [ -f "$file" ]; then
            local filename=$(basename "$file")
            local duration=$(ffprobe -v quiet -show_entries format=duration -of csv="p=0" "$file" 2>/dev/null || echo "0")
            
            echo "#EXTINF:$duration,$filename" >> "$playlist_file"
            echo "$filename" >> "$playlist_file"
        fi
    done
    
    echo -e "${GREEN}Playlist created: $playlist_file${NC}"
}

# Function to generate conversion report
generate_report() {
    local report_file="$OUTPUT_DIR/conversion_report.txt"
    
    echo -e "${BLUE}Generating conversion report...${NC}"
    
    cat > "$report_file" << EOF
DRM Content Conversion Report
Generated: $(date)
Source Directory: $DRM_DEBUG_DIR
Output Directory: $OUTPUT_DIR

=== Conversion Summary ===
EOF

    local converted_count=0
    local failed_count=0
    
    for file in "$OUTPUT_DIR"/*; do
        if [ -f "$file" ] && [[ ! "$file" == *.txt ]] && [[ ! "$file" == *.m3u ]]; then
            converted_count=$((converted_count + 1))
            
            local filename=$(basename "$file")
            local size=$(stat -f%z "$file" 2>/dev/null || stat -c%s "$file" 2>/dev/null)
            
            echo "Converted: $filename ($size bytes)" >> "$report_file"
            
            # Get media info if possible
            if command -v ffprobe > /dev/null 2>&1; then
                local info=$(ffprobe -v quiet -show_entries format=duration,format_name -of csv="p=0" "$file" 2>/dev/null || echo "unknown,unknown")
                echo "  Format: $info" >> "$report_file"
            fi
        fi
    done
    
    echo "" >> "$report_file"
    echo "Total converted files: $converted_count" >> "$report_file"
    echo "Failed conversions: $failed_count" >> "$report_file"
    
    echo -e "${GREEN}Conversion report saved: $report_file${NC}"
}

# Main conversion routine
main() {
    echo "Checking dependencies..."
    check_dependencies
    
    echo "Source directory: $DRM_DEBUG_DIR"
    echo "Output directory: $OUTPUT_DIR"
    echo ""
    
    # Create output directory
    mkdir -p "$OUTPUT_DIR"
    
    # Check if there are files to convert
    if [ -z "$(ls -A "$DRM_DEBUG_DIR" 2>/dev/null)" ]; then
        echo -e "${YELLOW}No files found in DRM debug directory.${NC}"
        exit 0
    fi
    
    # Convert each file based on type
    for file in "$DRM_DEBUG_DIR"/*; do
        if [ -f "$file" ] && [[ ! "$file" == *.meta ]]; then
            case "$file" in
                *.h264)
                    convert_h264 "$file"
                    ;;
                *.aac)
                    convert_aac "$file" 
                    ;;
                *.bin)
                    convert_binary "$file"
                    ;;
                *)
                    echo -e "${YELLOW}Skipping unknown file type: $(basename "$file")${NC}"
                    ;;
            esac
        fi
    done
    
    # Create playlist and report
    create_playlist
    generate_report
    
    echo -e "${GREEN}Conversion complete!${NC}"
    echo "Converted files saved to: $OUTPUT_DIR"
    echo ""
    echo "Next steps:"
    echo "  View files: ls -la $OUTPUT_DIR"
    echo "  Play playlist: vlc $OUTPUT_DIR/converted_content.m3u"
    echo "  View report: cat $OUTPUT_DIR/conversion_report.txt"
}

# Run main function
main "$@"