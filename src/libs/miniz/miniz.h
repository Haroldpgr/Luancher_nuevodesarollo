// miniz.h (Versión minimalista para API ZIP que usa NewCrearInstanceWidget.cpp)
#ifndef MINIZ_HEADER_INCLUDED // Guarda de inclusión tradicional
#define MINIZ_HEADER_INCLUDED

#include <stdlib.h> // Para size_t
#include <time.h>   // Para time_t

#ifdef __cplusplus
extern "C" {
#endif

// Definición de MINIZ_EXPORT para compilación estática
#ifndef MINIZ_EXPORT
#define MINIZ_EXPORT
#endif

// Tipos básicos de miniz (solo los necesarios para las funciones ZIP)
typedef unsigned char mz_uint8;
typedef signed short mz_int16;
typedef unsigned short mz_uint16;
typedef unsigned int mz_uint32;
typedef int mz_bool;
typedef size_t mz_uint;
typedef unsigned long mz_ulong;

#if defined(_MSC_VER)
    typedef long long mz_int64;
    typedef unsigned long long mz_uint64;
#else
    // Asumir que stdint.h está disponible o que estos tipos son universalmente compatibles
    #include <stdint.h> // Para int64_t y uint64_t
    typedef int64_t mz_int64;
    typedef uint64_t mz_uint64;
#endif


#ifndef MINIZ_NO_TIME // Si no se define MINIZ_NO_TIME, se usa time_t
    typedef time_t mz_time_t;
#else
    typedef mz_uint32 mz_time_t; // Un placeholder si MINIZ_NO_TIME está definido
#endif


#define MZ_FALSE (0)
#define MZ_TRUE (1)

// --- Definiciones para la API ZIP ---

#define MZ_ZIP_MAX_ARCHIVE_FILENAME_SIZE (512)
#define MZ_ZIP_MAX_ARCHIVE_FILE_COMMENT_SIZE (512)


typedef enum mz_zip_error_e {
    MZ_ZIP_NO_ERROR = 0,
    MZ_ZIP_UNDEFINED_ERROR,
    MZ_ZIP_TOO_MANY_FILES,
    MZ_ZIP_FILE_TOO_LARGE,
    MZ_ZIP_UNSUPPORTED_METHOD,
    MZ_ZIP_UNSUPPORTED_ENCRYPTION,
    MZ_ZIP_UNSUPPORTED_FEATURE,
    MZ_ZIP_FAILED_FINDING_CENTRAL_DIR,
    MZ_ZIP_NOT_AN_ARCHIVE,
    MZ_ZIP_INVALID_HEADER_OR_CORRUPTED,
    MZ_ZIP_UNSUPPORTED_MULTIDISK,
    MZ_ZIP_DECOMPRESSION_FAILED,
    MZ_ZIP_COMPRESSION_FAILED,
    MZ_ZIP_UNEXPECTED_DECOMPRESSED_SIZE,
    MZ_ZIP_CRC_CHECK_FAILED,
    MZ_ZIP_UNSUPPORTED_CDIR_SIZE,
    MZ_ZIP_ALLOC_FAILED,
    MZ_ZIP_FILE_OPEN_FAILED,
    MZ_ZIP_FILE_CREATE_FAILED,
    MZ_ZIP_FILE_WRITE_FAILED,
    MZ_ZIP_FILE_READ_FAILED,
    MZ_ZIP_FILE_CLOSE_FAILED,
    MZ_ZIP_FILE_SEEK_FAILED,
    MZ_ZIP_FILE_STAT_FAILED,
    MZ_ZIP_INVALID_PARAMETER,
    MZ_ZIP_INVALID_FILENAME,
    MZ_ZIP_BUF_TOO_SMALL,
    MZ_ZIP_INTERNAL_ERROR,
    MZ_ZIP_FILE_NOT_FOUND,
    MZ_ZIP_ARCHIVE_TOO_LARGE,
    MZ_ZIP_VALIDATION_FAILED,
    MZ_ZIP_WRITE_CALLBACK_FAILED,
    MZ_ZIP_TOTAL_ERRORS
} mz_zip_error;

typedef struct mz_zip_archive_file_stat_s {
    mz_uint32 m_file_index;
    mz_uint64 m_central_dir_ofs;
    mz_uint16 m_version_made_by;
    mz_uint16 m_version_needed;
    mz_uint16 m_bit_flag;
    mz_uint16 m_method;
    mz_time_t m_time;
    mz_uint32 m_crc32;
    mz_uint64 m_comp_size;
    mz_uint64 m_uncomp_size;
    mz_uint16 m_internal_attr;
    mz_uint32 m_external_attr;
    mz_uint64 m_local_header_ofs;
    mz_uint16 m_filename_len;
    mz_uint16 m_extra_len;
    mz_uint16 m_comment_len;
    char m_filename[MZ_ZIP_MAX_ARCHIVE_FILENAME_SIZE]; // Necesario para file_stat
    // char m_comment[MZ_ZIP_MAX_ARCHIVE_FILE_COMMENT_SIZE]; // No lo usamos directamente
    mz_bool m_is_directory;
} mz_zip_archive_file_stat;

struct mz_zip_internal_state_tag;

typedef struct mz_zip_archive_s {
    mz_uint64 m_archive_size;
    mz_uint64 m_central_directory_file_ofs;
    mz_uint32 m_total_files;
    mz_uint m_zip_mode;

    void *m_pAlloc;
    void *m_pFree;
    void *m_pRealloc;
    void *m_pAlloc_opaque;

    void *m_pRead;
    void *m_pWrite;
    void *m_pNeeds_keepalive;
    void *m_pIO_opaque;

    struct mz_zip_internal_state_tag *m_pState;
    mz_zip_error m_last_error;

} mz_zip_archive;


// Funciones de la API ZIP que estamos usando
MINIZ_EXPORT mz_bool mz_zip_reader_init_file(mz_zip_archive *pZip, const char *pFilename, mz_uint32 flags);
MINIZ_EXPORT mz_uint mz_zip_reader_get_num_files(mz_zip_archive *pZip);
MINIZ_EXPORT mz_bool mz_zip_reader_file_stat(mz_zip_archive *pZip, mz_uint file_index, mz_zip_archive_file_stat *pStat);
MINIZ_EXPORT mz_uint mz_zip_reader_get_filename(mz_zip_archive *pZip, mz_uint file_index, char *pFilename, mz_uint filename_buf_size);
MINIZ_EXPORT mz_bool mz_zip_reader_extract_file_to_file(mz_zip_archive *pZip, const char *pArchive_name, const char *pDst_filename, mz_uint flags);
MINIZ_EXPORT mz_bool mz_zip_reader_end(mz_zip_archive *pZip);

#ifdef __cplusplus
}
#endif

#endif // MINIZ_HEADER_INCLUDED
