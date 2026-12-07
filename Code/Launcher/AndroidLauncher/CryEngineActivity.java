
package com.crytek.cryengine;

import android.util.Log;

import java.io.BufferedReader;
import java.io.File;
import java.io.FileNotFoundException;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStreamReader;
import java.nio.charset.StandardCharsets;
import java.util.zip.ZipEntry;
import java.util.zip.ZipInputStream;

import org.libsdl.app.SDLActivity;

public class CryEngineActivity extends SDLActivity {
    private static final String TAG = "Cry";

    @Override
    protected String[] getArguments() {
        try (BufferedReader versionFile = new BufferedReader(new InputStreamReader(
                getAssets().open("project.sha256"), StandardCharsets.US_ASCII))) {
            String version = versionFile.readLine();
            if (version == null || !version.matches("[0-9a-f]{64}")) {
                throw new IOException("Invalid packaged project version");
            }
            File project = installProject(version);
            return new String[] {project.getAbsolutePath()};
        } catch (FileNotFoundException missing) {
            // The legacy launcher can still load a project deployed outside the APK.
            Log.e(TAG, "Packaged project asset is missing", missing);
            return super.getArguments();
        } catch (IOException error) {
            Log.e(TAG, "Could not install packaged project", error);
            return super.getArguments();
        }
    }

    private File installProject(String version) throws IOException {
        File projects = new File(getFilesDir(), "projects");
        File installed = new File(projects, version);
        if (new File(installed, "game.cryproject").isFile()) {
            Log.i(TAG, "Using installed project assets");
            return installed;
        }

        File pending = new File(projects, version + ".partial");
        removeInstallation(pending);
        makeDirectory(pending);
        String rootPath = pending.getCanonicalPath() + File.separator;
        try (ZipInputStream archive = new ZipInputStream(getAssets().open("project.zip"))) {
            byte[] buffer = new byte[128 * 1024];
            ZipEntry entry;
            while ((entry = archive.getNextEntry()) != null) {
                File destination = new File(pending, entry.getName());
                if (!destination.getCanonicalPath().startsWith(rootPath)) {
                    throw new IOException("Invalid packaged project path " + entry.getName());
                }
                if (entry.isDirectory()) {
                    makeDirectory(destination);
                    continue;
                }
                makeDirectory(destination.getParentFile());
                try (FileOutputStream output = new FileOutputStream(destination)) {
                    int count;
                    while ((count = archive.read(buffer)) != -1) {
                        output.write(buffer, 0, count);
                    }
                }
            }
        }
        if (!new File(pending, "game.cryproject").isFile() || !pending.renameTo(installed)) {
            throw new IOException("Could not publish the installed project");
        }
        Log.i(TAG, "Installed packaged project assets");
        return installed;
    }

    private static void makeDirectory(File directory) throws IOException {
        if (!directory.isDirectory() && !directory.mkdirs()) {
            throw new IOException("Could not create " + directory);
        }
    }

    private static void removeInstallation(File path) throws IOException {
        if (path.isDirectory()) {
            File[] files = path.listFiles();
            if (files == null) {
                throw new IOException("Could not list " + path);
            }
            for (File file : files) {
                removeInstallation(file);
            }
        }
        if (path.exists() && !path.delete()) {
            throw new IOException("Could not remove " + path);
        }
    }
}

