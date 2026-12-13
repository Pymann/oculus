struct Job {
    int priority;
};

int lambda_finish(Job *job)
{
    auto finish = [](Job *done) {
        delete done;
        return done->priority;
    };
    return finish(job);
}
