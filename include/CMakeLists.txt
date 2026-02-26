

target_sources(${PROJECT_NAME}
        PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}/RcpFilter.h
        ${CMAKE_CURRENT_LIST_DIR}/qPotreeIO.h
        ${CMAKE_CURRENT_LIST_DIR}/RcsFilter.h
        )

target_include_directories(${PROJECT_NAME}
        PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
        )
