// Keeps the app data directory (Environment::GetAppDataPath) in IndexedDB so
// saved files outlive the page.
addToLibrary({
    $BibimAppData__deps: ['$FS', '$IDBFS', '$addOnPreRun', '$addRunDependency', '$removeRunDependency'],
    $BibimAppData__postset: 'addOnPreRun(BibimAppData.mount);',
    $BibimAppData: {
        directory: '/appdata',
        loaded: false,
        saving: false,
        savePending: false,

        // main() waits until the saved files are loaded.
        mount() {
            FS.mkdir(BibimAppData.directory);
            // Node has no IndexedDB.
            if (typeof indexedDB == 'undefined')
                return;

            FS.mount(IDBFS, {}, BibimAppData.directory);
            addRunDependency('BibimAppData');
            FS.syncfs(true, (error) => {
                // After a partial load, saving would delete the files that did not load.
                if (error)
                    err(`Could not load the app data: ${error}`);
                else
                    BibimAppData.loaded = true;
                removeRunDependency('BibimAppData');
            });
        },

        save() {
            if (!BibimAppData.loaded)
                return;
            if (BibimAppData.saving) {
                BibimAppData.savePending = true;
                return;
            }

            BibimAppData.saving = true;
            FS.syncfs(false, (error) => {
                if (error)
                    err(`Could not save the app data: ${error}`);
                BibimAppData.saving = false;
                if (BibimAppData.savePending) {
                    BibimAppData.savePending = false;
                    BibimAppData.save();
                }
            });
        },
    },

    BibimSaveAppData__deps: ['$BibimAppData'],
    BibimSaveAppData: () => BibimAppData.save(),
});
