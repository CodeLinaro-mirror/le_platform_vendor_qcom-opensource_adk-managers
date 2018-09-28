
Using the ADK-SKELETON project
-----------------------------------------
If you need to create a new adk module, please copy the adk-skeleton layout.
Note that you will need to install the Google Test framework first:
```
sudo apt-get install libgtest-dev

# Now build the gtest package; I assume cmake is already installed:
cd /usr/src/gtest
sudo cmake CMakeLists.txt
sudo make

# symlink the libgtest.a and libgtest_main.a to your /usr/lib directory:
sudo ln libgtest_main.a /usr/lib/libgtest_main.a
sudo ln libgtest.a /usr/lib/libgtest.a
```

To build the skeleton project, like the others:
```
cd adk-skeleton
mkdir build
cd build
cmake ...
make
```
These steps will build the adk-skeleton application and also adk-skeleton-UnitTests. Projects based off the adk-skeleton will have a <project>-UnitTest app built.
The following directory structure is used:
 ```
 adk-skeleton
    !--src
       !------CMakeLists.txt     // Instructions for cmake to create makefiles for your project
       !------adk-skeleton.cc    // module code
       !------adk-skeleton.h     // private header file(s)
       !------main.cc            // example code demonstrating the module, contains main()
    !--test
       !------adk-skeleton-UnitTests.cc      // gtest unit test application
 ```
 Place your public header file at a top level, under adk-modules/include/adk-skeleton

 Modify the CMakeLists.txt file to refer to your source code names, add any other library dependencies you have.
 
 
   



