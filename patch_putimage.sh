#!/bin/bash
sed -i '' 's/ON ERROR GOTO err_text_to_text_scale/ON _LOCAL ERROR GOTO err_text_to_text_scale/g' tests/compile_tests/graphics/putimage_test.bas
sed -i '' 's/ON ERROR GOTO err_text_to_gfx_scale/ON _LOCAL ERROR GOTO err_text_to_gfx_scale/g' tests/compile_tests/graphics/putimage_test.bas
sed -i '' 's/ON ERROR GOTO err_text_to_gfx2/ON _LOCAL ERROR GOTO err_text_to_gfx2/g' tests/compile_tests/graphics/putimage_test.bas
sed -i '' 's/ON ERROR GOTO err_gfx_to_text/ON _LOCAL ERROR GOTO err_gfx_to_text/g' tests/compile_tests/graphics/putimage_test.bas
