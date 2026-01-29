set(DEPENDENT_MP_BIN2HEXpic32cmpl10_mvio_vscode_harmony_default_oLKPvW4T "c:/Program Files/Microchip/xc32/v5.00/bin/xc32-bin2hex.exe")
set(DEPENDENT_DEPENDENT_TARGET_ELFpic32cmpl10_mvio_vscode_harmony_default_oLKPvW4T ${CMAKE_CURRENT_LIST_DIR}/../../../../out/pic32cmpl10-mvio-vscode-harmony/default.elf)
set(DEPENDENT_TARGET_DIRpic32cmpl10_mvio_vscode_harmony_default_oLKPvW4T ${CMAKE_CURRENT_LIST_DIR}/../../../../out/pic32cmpl10-mvio-vscode-harmony)
set(DEPENDENT_BYPRODUCTSpic32cmpl10_mvio_vscode_harmony_default_oLKPvW4T ${DEPENDENT_TARGET_DIRpic32cmpl10_mvio_vscode_harmony_default_oLKPvW4T}/${sourceFileNamepic32cmpl10_mvio_vscode_harmony_default_oLKPvW4T}.c)
add_custom_command(
    OUTPUT ${DEPENDENT_TARGET_DIRpic32cmpl10_mvio_vscode_harmony_default_oLKPvW4T}/${sourceFileNamepic32cmpl10_mvio_vscode_harmony_default_oLKPvW4T}.c
    COMMAND ${DEPENDENT_MP_BIN2HEXpic32cmpl10_mvio_vscode_harmony_default_oLKPvW4T} --image ${DEPENDENT_DEPENDENT_TARGET_ELFpic32cmpl10_mvio_vscode_harmony_default_oLKPvW4T} --image-generated-c ${sourceFileNamepic32cmpl10_mvio_vscode_harmony_default_oLKPvW4T}.c --image-generated-h ${sourceFileNamepic32cmpl10_mvio_vscode_harmony_default_oLKPvW4T}.h --image-copy-mode ${modepic32cmpl10_mvio_vscode_harmony_default_oLKPvW4T} --image-offset ${addresspic32cmpl10_mvio_vscode_harmony_default_oLKPvW4T} 
    WORKING_DIRECTORY ${DEPENDENT_TARGET_DIRpic32cmpl10_mvio_vscode_harmony_default_oLKPvW4T}
    DEPENDS ${DEPENDENT_DEPENDENT_TARGET_ELFpic32cmpl10_mvio_vscode_harmony_default_oLKPvW4T})
add_custom_target(
    dependent_produced_source_artifactpic32cmpl10_mvio_vscode_harmony_default_oLKPvW4T 
    DEPENDS ${DEPENDENT_TARGET_DIRpic32cmpl10_mvio_vscode_harmony_default_oLKPvW4T}/${sourceFileNamepic32cmpl10_mvio_vscode_harmony_default_oLKPvW4T}.c
    )
