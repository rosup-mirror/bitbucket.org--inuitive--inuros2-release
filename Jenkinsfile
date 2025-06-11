pipeline{
    agent none
    parameters {
        string(name: 'INUSW_VERSION_NAME', defaultValue: 'InuSW_4_32_0', description: 'InuSW version name to work with.')
        string(name: 'INUSW_VERSION_NUM', defaultValue: '4.32.0005.01', description: 'InuSW version to work with.')
        string(name: 'GIT_BRANCH', defaultValue: 'master', description: 'InuRos git branch')
    }
    environment {
        CONAN_CRED = credentials("ConanCred")
    }
    options { timestamps () }
    stages{
        stage("updateVersion") {
            parallel {
                stage("linux_gcc-7.4_x86_64-UB08") {
                    agent { label "UB08" }
                    steps {
                        dir('/local/home/ros2_ws/src/inuros2-jenkins02'){
                            checkout scm
                            sh '''
                                chmod +x ./configuration/checkout.sh
                                if [ $? -ne 0 ]; then
                                    echo "ERROR - failed to chmod of script"
                                    exit 1
                                fi
                                
                                ./configuration/checkout.sh "${INUSW_VERSION_NAME}" "${INUSW_VERSION_NUM}" "${GIT_BRANCH}" "linux_gcc-7.4_x86_64" "conan" 
                                if [ $? -ne 0 ]; then
                                    echo "ERROR while executing configuration/checkout.sh"
                                    exit 1
                                else 
                                    echo "Checkout of InuROS SUCCEEDED"
                                fi
                            '''
                        }
                    }
                }
                stage("linux_gcc-7.4_x86_64-UB20") {
                    agent { label "UB20" }
                    steps {
                        dir('/local/home/ros2_ws/src/inuros2-jenkins02'){
                        checkout scm
                            sh'''
                                set +e

                                chmod +x configuration/checkout.sh
                                if [ $? -ne 0 ]; then
                                    echo "ERROR - failed to chmod of script"
                                    exit 1
                                fi
                                
                                ./configuration/checkout.sh "${INUSW_VERSION_NAME}" "${INUSW_VERSION_NUM}" "${GIT_BRANCH}" "linux_gcc-7.4_x86_64" "conan"
                                if [ $? -ne 0 ]; then
                                    echo "ERROR while executing configuration/checkout.sh"
                                    exit 1
                                else 
                                    echo "Checkout of InuROS SUCCEEDED"
                                fi
                            '''
                        }
                    }
                }
                stage("linux_gcc-7.3_armv8-inu-arm-09") {
                    agent { label "inu-arm-09" }
                    steps {
                        dir('/local/home/ros2_ws/src/inuros2-jenkins02'){
                        checkout scm
                            sh'''
                                set +e
                                chmod +x configuration/checkout.sh
                                if [ $? -ne 0 ]; then
                                    echo "ERROR - failed to chmod of script"
                                    exit 1
                                fi
                                
                                ./configuration/checkout.sh "${INUSW_VERSION_NAME}" "${INUSW_VERSION_NUM}" "${GIT_BRANCH}" "linux_gcc-7.3_armv8" "conan"
                                if [ $? -ne 0 ]; then
                                    echo "ERROR while executing configuration/checkout.sh"
                                    exit 1
                                else 
                                    echo "Checkout of InuROS SUCCEEDED"
                                fi
                            '''
                        }
                    }
                }
                stage("linux_gcc-7.3_armv8-inu-arm-16") {
                    agent { label "inu-arm-16" }
                    steps {
                        dir('/local/home/ros2_ws/src/inuros2-jenkins02'){
                        checkout scm
                            sh'''
                                set +e

                                chmod +x configuration/checkout.sh
                                if [ $? -ne 0 ]; then
                                    echo "ERROR - failed to chmod of script"
                                    exit 1
                                fi
                                ./configuration/checkout.sh "${INUSW_VERSION_NAME}" "${INUSW_VERSION_NUM}" "${GIT_BRANCH}" "linux_gcc-7.3_armv8" "conan"
                                if [ $? -ne 0 ]; then
                                    echo "ERROR while executing configuration/checkout.sh"
                                    exit 1
                                else 
                                    echo "Checkout of InuROS SUCCEEDED"
                                fi
                            '''
                        }
                    }
                }
            }
        }
        stage("package") {
            parallel {
                stage("linux_gcc-7.4_x86_64-UB08") {
                    agent { label "UB08" }
                    steps {
                        dir('/local/home/ros2_ws/src/inuros2-jenkins02'){
                            sh'''
                                # Required for SDK build
                                export JAVA_HOME=/usr/lib/jvm/java-11-openjdk-amd64

                                cd /local/home/ros2_ws/src/inuros2-jenkins02
                                if [ $? -ne 0 ]; then
                                    echo "ERROR - InuROS folder doesn't exist"
                                    exit 1
                                fi
                                
                                #chmod +x ./configuration/shared_to_local_path_converter.sh
                                # . ./configuration/shared_to_local_path_converter.sh || exit 1
                                export DEB_BUILD_OPTIONS=nocheck

                                chmod +x configuration/build.sh
                                if [ $? -ne 0 ]; then
                                    echo "ERROR - chmod command failed"
                                    exit 1
                                fi
                                export DEBIAN_BUILD=1
                                INUROS_VERSION_NUM="$(cat ./configuration/version.txt)"
                                ./configuration/build.sh "${INUROS_VERSION_NUM}"  "linux_gcc-7.4_x86_64" "/local/home/ros2_ws/" "humble" "conan" "cmake" "1"
                                if [ $? -ne 0 ]; then
                                    echo "ERROR while executing configuration/build.sh"
                                    exit 1
                                else
                                    echo "Build of InuROS SUCCEEDED"
                                fi
                                cd /local/home/ros2_ws/ || exit 1
                                DEB_NAME=$(ls ros-humble-inuros2_2*.deb)
                                dpkg-deb -x ${DEB_NAME} tmp
                                dpkg-deb -e ${DEB_NAME} tmp/DEBIAN
                                rm -f ros-humble-inuros2_*.deb
                                dpkg-deb -Zgzip -b tmp ${DEB_NAME}
                                exit 0
                            '''
                        }
                    }
                }
                stage("linux_gcc-7.4_x86_64-UB20") {
                    agent { label "UB20" }
                    steps {
                        dir('/local/home/ros2_ws/src/inuros2-jenkins02'){
                            sh'''
                                # Required for SDK build
                                export JAVA_HOME=/usr/lib/jvm/java-11-openjdk-amd64

                                cd /local/home/ros2_ws/src/inuros2-jenkins02
                                if [ $? -ne 0 ]; then
                                    echo "ERROR - InuROS folder doesn't exist"
                                    exit 1
                                fi

                                chmod +x ./configuration/shared_to_local_path_converter.sh
                                . ./configuration/shared_to_local_path_converter.sh || exit 1

                                chmod +x configuration/build.sh
                                if [ $? -ne 0 ]; then
                                    echo "ERROR - chmod command failed"
                                    exit 1
                                fi
                                INUROS_VERSION_NUM="$(cat ./configuration/version.txt)"
                                ./configuration/build.sh "${INUROS_VERSION_NUM}"  "linux_gcc-7.4_x86_64" "/local/home/ros2_ws" "galactic" "conan" "cmake"
                                if [ $? -ne 0 ]; then
                                    echo "ERROR while executing configuration/build.sh"
                                    exit 1
                                else 
                                    echo "Build of InuROS SUCCEEDED"
                                fi
                                exit 0
                            '''
                        }
                    }
                }
                stage("linux_gcc-7.3_armv8-inu-arm-09") {
                    agent { label "inu-arm-09" }
                    steps {
                        dir('/local/home/ros2_ws/src/inuros2-jenkins02'){
                            sh'''
                                # Required for SDK build
                                export JAVA_HOME=/usr/lib/jvm/java-11-openjdk-arm64/

                                cd /local/home/ros2_ws/src/inuros2-jenkins02
                                if [ $? -ne 0 ]; then
                                    echo "ERROR - InuROS folder doesn't exist"
                                    exit 1
                                fi

                                chmod +x ./configuration/shared_to_local_path_converter.sh
                                . ./configuration/shared_to_local_path_converter.sh || exit 1

                                chmod +x configuration/build.sh
                                if [ $? -ne 0 ]; then
                                    echo "ERROR - chmod command failed"
                                    exit 1
                                fi

                                INUROS_VERSION_NUM="$(cat ./configuration/version.txt)"
                                ./configuration/build.sh "${INUROS_VERSION_NUM}" "linux_gcc-7.3_armv8" "/local/home/ros2_ws" "galactic" "conan" "cmake"
                                if [ $? -ne 0 ]; then
                                    echo "ERROR while executing configuration/build.sh"
                                    exit 1
                                else 
                                    echo "Build of InuROS SUCCEEDED"
                                fi
                                exit 0
                            '''
                        }
                    }
                }
                stage("linux_gcc-7.3_armv8-inu-arm-16") {
                    agent { label "inu-arm-16" }
                    steps {
                        dir('/local/home/ros2_ws/src/inuros2-jenkins02'){
                            sh'''
                                # Required for SDK build
                                export JAVA_HOME=/usr/lib/jvm/java-11-openjdk-arm64/

                                cd /local/home/ros2_ws/src/inuros2-jenkins02
                                if [ $? -ne 0 ]; then
                                    echo "ERROR - InuROS folder doesn't exist"
                                    exit 1
                                fi

                                chmod +x ./configuration/shared_to_local_path_converter.sh
                                . ./configuration/shared_to_local_path_converter.sh || exit 1

                                chmod +x configuration/build.sh
                                if [ $? -ne 0 ]; then
                                    echo "ERROR - chmod command failed"
                                    exit 1
                                fi
                                INUROS_VERSION_NUM="$(cat ./configuration/version.txt)"
                                ./configuration/build.sh "${INUROS_VERSION_NUM}"  "linux_gcc-7.3_armv8" "/local/home/ros2_ws" "humble" "conan" "cmake"
                                if [ $? -ne 0 ]; then
                                    echo "ERROR while executing configuration/build.sh"
                                    exit 1
                                else 
                                    echo "Build of InuROS SUCCEEDED"
                                fi
                                exit 0
                            '''
                        }
                    }
                }
            }
        }
        stage("deploy") {
            agent { label 'UB08' }
            when {
                beforeAgent true
                anyOf {
                    branch 'dev'
                    branch 'master'
                    branch 'InuSW_*'
                }
            }
            steps {
                dir('/local/home/ros2_ws/src/inuros2-jenkins02'){
                    sh'''
                        chmod +x ./configuration/deploy.sh
                        ./configuration/deploy.sh
                    '''
                }
            }
        }
        stage("tagging") {
            agent { label 'UB08' }
            when {
                beforeAgent true
                anyOf {
                    branch 'dev'
                    branch 'master'
                    branch 'InuSW_*'
                }
            }
            options { skipDefaultCheckout() }
            steps {
                dir('/local/home/ros2_ws/src/inuros2-jenkins02'){
                    sh '''
                        set -x
                        INUROS_VERSION_NUM="$(cat ./configuration/version.txt)"
                        ###- inuros2:<inuros2 version>:inudev:<inudev version> -###
                        new_build_vcs="inuros2:${INUROS_VERSION_NUM}:inudev:${INUSW_VERSION_NUM}"
                        echo ${new_build_vcs} >> configuration/inuros_build_vcs.csv

                        git add configuration/inuros_build_vcs.csv
                        git add include/Version.h
                        git commit -m "JID:NON-1 Update version in ${BRANCH_NAME} to ${INUROS_VERSION_NUM}"
                        git push -u origin ${BRANCH_NAME}
                    '''
                }
            }
        }
    }
    post{
        always{
            echo "=========== Pipeline finished. Check next messages. ==============="
        }
        success{
            echo "================= Pipeline executed successfully =================="
        }
        failure {
            script {
                def buildLogUrl = "${env.BUILD_URL}console"
                def emailContent = """
                    <p>Build Status: FAILURE</p>
					<p>Project: <a href="${env.JOB_URL}">${env.JOB_NAME}</a></p>
                    <p>Build Number: ${env.BUILD_NUMBER}</p>
                    <p>See the <a href="${buildLogUrl}">Build Log</a></p>
                """

                emailext(
                    subject: "FAILURE: Jenkins Build - ${env.JOB_NAME} #${env.BUILD_NUMBER}",
                    body: emailContent,
                    to: 'dorl@inuitive-tech.com, amiads@inuitive-tech.com, odedn@inuitive-tech.com, hadass@inuitive-tech.com, idol@inuitive-tech.com'
                )
            }
        }
    }
}
