option( PLUGIN_IO_QRECAPIO "Install qReCapIO plugin to read & write Autodesk ReCap Pro pointcloud files." OFF)

if( PLUGIN_IO_QRECAPIO )

    message( STATUS "install qReCapIO plugin." )

    project( QRECAPIO_IO_PLUGIN )

    AddPlugin( NAME ${PROJECT_NAME} TYPE io )

    add_subdirectory( include )

    add_subdirectory( src )

endif()